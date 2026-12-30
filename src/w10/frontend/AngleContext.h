#pragma once

#include <EGL/egl.h>
#include <cstdint>

namespace Butterscotch
{
    public ref class AngleContext sealed
    {
    public:
        AngleContext();

        bool Initialize(Windows::UI::Xaml::Controls::SwapChainPanel^ panel);
        void Shutdown();
        bool RecreateSurface();
        bool MakeCurrent();
        bool SwapBuffers();
        void QuerySize(int32_t* width, int32_t* height);

    private:
        bool CreateSurface();
        void DestroySurface();

        Windows::UI::Xaml::Controls::SwapChainPanel^ m_panel;
        EGLDisplay m_display;
        EGLConfig m_config;
        EGLSurface m_surface;
        EGLContext m_context;
        bool m_eglInitialized;
    };
}
