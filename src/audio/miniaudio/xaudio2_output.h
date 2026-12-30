#ifndef _BS_XAUDIO2_OUTPUT_H_
#define _BS_XAUDIO2_OUTPUT_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MaXAudio2Output MaXAudio2Output;
typedef void (*MaXAudio2RenderProc)(void* userData, float* frames, uint32_t frameCount);

MaXAudio2Output* maXAudio2OutputCreate(void* userData, MaXAudio2RenderProc renderProc, uint32_t sampleRate, uint32_t channels, uint32_t framesPerBuffer);
void maXAudio2OutputSetSuspended(MaXAudio2Output* output, bool suspended);
void maXAudio2OutputDestroy(MaXAudio2Output* output);

#ifdef __cplusplus
}
#endif

#endif
