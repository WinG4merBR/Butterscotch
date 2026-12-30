#include "pch.h"
#include "AngleContext.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

using namespace Butterscotch;
using namespace Windows::UI::Xaml::Controls;

AngleContext::AngleContext()
    : m_panel(nullptr),
      m_display(EGL_NO_DISPLAY),
      m_config(nullptr),
      m_surface(EGL_NO_SURFACE),
      m_context(EGL_NO_CONTEXT),
      m_eglInitialized(false)
{
}

bool AngleContext::Initialize(SwapChainPanel^ panel)
{
    if (panel == nullptr)
        return false;

    m_panel = panel;

    // Windows 10 Mobile devices using D3D11 feature level 9.3 need an explicit
    // 9.3 display request. If the device supports a higher feature level and
    // rejects that request, fall back to an unrestricted D3D11 display.
    const EGLint mobileAttribs[] =
    {
        EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_D3D11_ANGLE,
        EGL_PLATFORM_ANGLE_MAX_VERSION_MAJOR_ANGLE, 9,
        EGL_PLATFORM_ANGLE_MAX_VERSION_MINOR_ANGLE, 3,
        EGL_NONE
    };
    const EGLint defaultAttribs[] =
    {
        EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_D3D11_ANGLE,
        EGL_NONE
    };

    PFNEGLGETPLATFORMDISPLAYEXTPROC getPlatformDisplay =
        reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));

    if (getPlatformDisplay != nullptr)
    {
        m_display = getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE, EGL_DEFAULT_DISPLAY, mobileAttribs);
        if (m_display == EGL_NO_DISPLAY)
            m_display = getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE, EGL_DEFAULT_DISPLAY, defaultAttribs);
    }

    if (m_display == EGL_NO_DISPLAY)
    {
        m_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    }

    if (m_display == EGL_NO_DISPLAY)
        return false;

    EGLint major = 0;
    EGLint minor = 0;
    if (!eglInitialize(m_display, &major, &minor))
    {
        m_display = EGL_NO_DISPLAY;
        return false;
    }
    m_eglInitialized = true;

    if (!eglBindAPI(EGL_OPENGL_ES_API))
        return false;

    const EGLint configAttribs[] =
    {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };

    EGLint numConfigs = 0;
    if (!eglChooseConfig(m_display, configAttribs, &m_config, 1, &numConfigs) || numConfigs < 1)
        return false;

    // Windows 10 Mobile (D3D11 feature level 9.3) supports OpenGL ES 2.0 via ANGLE.
    const EGLint contextAttribs[] =
    {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };

    m_context = eglCreateContext(m_display, m_config, EGL_NO_CONTEXT, contextAttribs);
    if (m_context == EGL_NO_CONTEXT)
        return false;

    if (!CreateSurface())
        return false;

    if (!eglMakeCurrent(m_display, m_surface, m_surface, m_context))
        return false;

    return true;
}

void AngleContext::Shutdown()
{
    if (m_display != EGL_NO_DISPLAY)
    {
        eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    }

    DestroySurface();

    if (m_display != EGL_NO_DISPLAY && m_context != EGL_NO_CONTEXT)
    {
        eglDestroyContext(m_display, m_context);
    }
    m_context = EGL_NO_CONTEXT;
    m_config = nullptr;

    if (m_display != EGL_NO_DISPLAY && m_eglInitialized)
    {
        eglTerminate(m_display);
    }
    m_display = EGL_NO_DISPLAY;
    m_eglInitialized = false;
    m_panel = nullptr;
}

bool AngleContext::CreateSurface()
{
    if (m_display == EGL_NO_DISPLAY || m_config == nullptr || m_panel == nullptr)
        return false;

    EGLNativeWindowType nativeWindow = reinterpret_cast<EGLNativeWindowType>(m_panel);
    m_surface = eglCreateWindowSurface(m_display, m_config, nativeWindow, nullptr);
    return m_surface != EGL_NO_SURFACE;
}

void AngleContext::DestroySurface()
{
    if (m_display != EGL_NO_DISPLAY && m_surface != EGL_NO_SURFACE)
    {
        eglDestroySurface(m_display, m_surface);
    }
    m_surface = EGL_NO_SURFACE;
}

bool AngleContext::RecreateSurface()
{
    if (!m_eglInitialized || m_panel == nullptr || m_context == EGL_NO_CONTEXT)
        return false;

    eglMakeCurrent(m_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    DestroySurface();

    if (!CreateSurface())
        return false;

    return eglMakeCurrent(m_display, m_surface, m_surface, m_context) == EGL_TRUE;
}

bool AngleContext::MakeCurrent()
{
    if (m_display == EGL_NO_DISPLAY || m_surface == EGL_NO_SURFACE || m_context == EGL_NO_CONTEXT)
        return false;

    return eglMakeCurrent(m_display, m_surface, m_surface, m_context) == EGL_TRUE;
}

bool AngleContext::SwapBuffers()
{
    if (m_display == EGL_NO_DISPLAY || m_surface == EGL_NO_SURFACE)
        return false;

    return eglSwapBuffers(m_display, m_surface) == EGL_TRUE;
}

void AngleContext::QuerySize(int32_t* width, int32_t* height)
{
    int32_t resultW = 0;
    int32_t resultH = 0;

    if (m_display != EGL_NO_DISPLAY && m_surface != EGL_NO_SURFACE)
    {
        EGLint surfaceW = 0;
        EGLint surfaceH = 0;
        if (eglQuerySurface(m_display, m_surface, EGL_WIDTH, &surfaceW) &&
            eglQuerySurface(m_display, m_surface, EGL_HEIGHT, &surfaceH) &&
            surfaceW > 0 && surfaceH > 0)
        {
            resultW = surfaceW;
            resultH = surfaceH;
        }
    }

    if ((resultW <= 0 || resultH <= 0) && m_panel != nullptr)
    {
        double scaleX = m_panel->CompositionScaleX;
        double scaleY = m_panel->CompositionScaleY;
        if (scaleX <= 0.0) scaleX = 1.0;
        if (scaleY <= 0.0) scaleY = 1.0;
        resultW = (int32_t)(m_panel->ActualWidth * scaleX + 0.5);
        resultH = (int32_t)(m_panel->ActualHeight * scaleY + 0.5);
    }

    if (width != nullptr) *width = resultW;
    if (height != nullptr) *height = resultH;
}
