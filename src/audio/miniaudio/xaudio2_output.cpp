#include <windows.h>
#include <xaudio2.h>
#include <stdlib.h>
#include <string.h>

#include "xaudio2_output.h"

extern "C" {
#include "log.h"
}

#define MA_XAUDIO2_BUFFER_COUNT 4

struct MaXAudio2Output {
    void* userData;
    MaXAudio2RenderProc renderProc;
    uint32_t sampleRate;
    uint32_t channels;
    uint32_t framesPerBuffer;

    IXAudio2* xaudio;
    IXAudio2MasteringVoice* master;
    IXAudio2SourceVoice* voice;
    HANDLE thread;
    HANDLE readyEvent;
    HRESULT initResult;
    float* buffers[MA_XAUDIO2_BUFFER_COUNT];
    uint32_t nextBuffer;
    bool warnedSubmitFailure;
    volatile LONG running;
    volatile LONG suspended;

    static DWORD WINAPI ThreadProc(LPVOID param)
    {
        MaXAudio2Output* out = (MaXAudio2Output*)param;
        HRESULT hr;
        bool comInitialized = false;

        hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        if (SUCCEEDED(hr)) {
            comInitialized = true;
        }

        hr = XAudio2Create(&out->xaudio, 0, XAUDIO2_DEFAULT_PROCESSOR);
        if (FAILED(hr)) {
            logError("Audio: XAudio2Create failed (HRESULT 0x%08X)\n", (unsigned)hr);
            out->initResult = hr;
            SetEvent(out->readyEvent);
            if (comInitialized) CoUninitialize();
            return 0;
        }

        hr = out->xaudio->CreateMasteringVoice(&out->master, out->channels, out->sampleRate, 0, NULL, NULL, AudioCategory_GameEffects);
        if (FAILED(hr)) {
            logError("Audio: CreateMasteringVoice failed (HRESULT 0x%08X)\n", (unsigned)hr);
            out->initResult = hr;
            out->xaudio->Release();
            out->xaudio = NULL;
            SetEvent(out->readyEvent);
            if (comInitialized) CoUninitialize();
            return 0;
        }

        WAVEFORMATEX format;
        memset(&format, 0, sizeof(format));
        format.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
        format.nChannels = (WORD)out->channels;
        format.nSamplesPerSec = out->sampleRate;
        format.wBitsPerSample = 32;
        format.nBlockAlign = (WORD)(out->channels * sizeof(float));
        format.nAvgBytesPerSec = out->sampleRate * format.nBlockAlign;

        hr = out->xaudio->CreateSourceVoice(&out->voice, &format, 0, 1.0f, NULL, NULL, NULL);
        if (FAILED(hr)) {
            logError("Audio: CreateSourceVoice failed (HRESULT 0x%08X)\n", (unsigned)hr);
            out->initResult = hr;
            out->master->DestroyVoice();
            out->master = NULL;
            out->xaudio->Release();
            out->xaudio = NULL;
            SetEvent(out->readyEvent);
            if (comInitialized) CoUninitialize();
            return 0;
        }

        size_t frameCount = (size_t)out->framesPerBuffer * out->channels;
        for (int i = 0; i < MA_XAUDIO2_BUFFER_COUNT; i++) {
            out->buffers[i] = (float*)malloc(frameCount * sizeof(float));
        }

        hr = out->voice->Start(0, 0);
        if (FAILED(hr)) {
            logError("Audio: SourceVoice Start failed (HRESULT 0x%08X)\n", (unsigned)hr);
            out->initResult = hr;
        } else {
            out->initResult = S_OK;
        }
        SetEvent(out->readyEvent);

        if (SUCCEEDED(out->initResult)) {
            while (InterlockedCompareExchange(&out->running, 1, 1) == 1) {
                if (InterlockedCompareExchange(&out->suspended, 1, 1) == 1) {
                    Sleep(10);
                    continue;
                }

                XAUDIO2_VOICE_STATE state;
                memset(&state, 0, sizeof(state));
                out->voice->GetState(&state, 0);

                while (state.BuffersQueued < MA_XAUDIO2_BUFFER_COUNT) {
                    float* buffer = out->buffers[out->nextBuffer];
                    out->renderProc(out->userData, buffer, out->framesPerBuffer);

                    XAUDIO2_BUFFER xbuffer;
                    memset(&xbuffer, 0, sizeof(xbuffer));
                    xbuffer.AudioBytes = (UINT32)(frameCount * sizeof(float));
                    xbuffer.pAudioData = (const BYTE*)buffer;

                    hr = out->voice->SubmitSourceBuffer(&xbuffer, NULL);
                    if (FAILED(hr)) {
                        if (!out->warnedSubmitFailure) {
                            logWarn("Audio: XAudio2 SubmitSourceBuffer failed (HRESULT 0x%08X)\n", (unsigned)hr);
                            out->warnedSubmitFailure = true;
                        }
                        break;
                    }

                    out->nextBuffer = (out->nextBuffer + 1) % MA_XAUDIO2_BUFFER_COUNT;
                    state.BuffersQueued++;
                }

                Sleep(5);
            }
        }

        if (out->voice != NULL) {
            out->voice->Stop(0, 0);
            out->voice->DestroyVoice();
            out->voice = NULL;
        }
        if (out->master != NULL) {
            out->master->DestroyVoice();
            out->master = NULL;
        }
        if (out->xaudio != NULL) {
            out->xaudio->Release();
            out->xaudio = NULL;
        }
        if (comInitialized) {
            CoUninitialize();
        }

        return 0;
    }
};

extern "C" MaXAudio2Output* maXAudio2OutputCreate(void* userData, MaXAudio2RenderProc renderProc, uint32_t sampleRate, uint32_t channels, uint32_t framesPerBuffer)
{
    MaXAudio2Output* out = (MaXAudio2Output*)calloc(1, sizeof(MaXAudio2Output));
    if (out == NULL) {
        return NULL;
    }

    out->userData = userData;
    out->renderProc = renderProc;
    out->sampleRate = sampleRate;
    out->channels = channels;
    out->framesPerBuffer = framesPerBuffer;
    out->initResult = E_FAIL;
    out->readyEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (out->readyEvent == NULL) {
        logError("Audio: Failed to create XAudio2 ready event\n");
        free(out);
        return NULL;
    }

    InterlockedExchange(&out->running, 1);
    out->thread = CreateThread(NULL, 0, MaXAudio2Output::ThreadProc, out, 0, NULL);
    if (out->thread == NULL) {
        logError("Audio: Failed to create XAudio2 thread\n");
        CloseHandle(out->readyEvent);
        free(out);
        return NULL;
    }

    WaitForSingleObject(out->readyEvent, INFINITE);
    if (FAILED(out->initResult)) {
        WaitForSingleObject(out->thread, INFINITE);
        CloseHandle(out->thread);
        CloseHandle(out->readyEvent);
        for (int i = 0; i < MA_XAUDIO2_BUFFER_COUNT; i++) {
            free(out->buffers[i]);
        }
        free(out);
        return NULL;
    }

    logInfo("Audio: XAudio2 output initialized (%u Hz, %u channels)\n", sampleRate, channels);
    return out;
}

extern "C" void maXAudio2OutputSetSuspended(MaXAudio2Output* output, bool suspended)
{
    if (output != NULL) {
        InterlockedExchange(&output->suspended, suspended ? 1 : 0);
    }
}

extern "C" void maXAudio2OutputDestroy(MaXAudio2Output* output)
{
    if (output == NULL) {
        return;
    }

    InterlockedExchange(&output->running, 0);
    if (output->thread != NULL) {
        WaitForSingleObject(output->thread, INFINITE);
        CloseHandle(output->thread);
    }
    if (output->readyEvent != NULL) {
        CloseHandle(output->readyEvent);
    }
    for (int i = 0; i < MA_XAUDIO2_BUFFER_COUNT; i++) {
        free(output->buffers[i]);
    }
    free(output);
}
