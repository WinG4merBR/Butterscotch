#include "pch.h"
#include "App.xaml.h"
#include "MainPage.xaml.h"
#include "butterscotch_win10mobile.h"

using namespace Butterscotch;

using namespace Platform;
using namespace Windows::ApplicationModel;
using namespace Windows::ApplicationModel::Activation;
using namespace Windows::Foundation;
using namespace Windows::Storage;
using namespace Windows::UI;
using namespace Windows::UI::Core;
using namespace Windows::UI::ViewManagement;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Interop;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI::Xaml::Navigation;

static Color MakeColor(unsigned char a, unsigned char r, unsigned char g, unsigned char b)
{
    Color c;
    c.A = a;
    c.R = r;
    c.G = g;
    c.B = b;
    return c;
}

static double ColorLuminance(const Color& c)
{
    return (0.299 * (double)c.R + 0.587 * (double)c.G + 0.114 * (double)c.B) / 255.0;
}

static Color BlendColor(const Color& a, const Color& b, double t)
{
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    double inv = 1.0 - t;
    return MakeColor(
        255,
        (unsigned char)((double)a.R * inv + (double)b.R * t + 0.5),
        (unsigned char)((double)a.G * inv + (double)b.G * t + 0.5),
        (unsigned char)((double)a.B * inv + (double)b.B * t + 0.5)
    );
}

static std::string Utf8FromString(String^ value)
{
    if (value == nullptr || value->Length() == 0)
        return std::string();

    int size = WideCharToMultiByte(
        CP_UTF8, 0,
        value->Data(), (int)value->Length(),
        nullptr, 0,
        nullptr, nullptr);
    if (size <= 0)
        return std::string();

    std::string result((size_t)size, '\0');
    WideCharToMultiByte(
        CP_UTF8, 0,
        value->Data(), (int)value->Length(),
        &result[0], size,
        nullptr, nullptr);
    return result;
}

static bool TrySetBrushColor(ResourceDictionary^ resources, String^ key, const Color& color)
{
    if (resources == nullptr) return false;
    try
    {
        SolidColorBrush^ brush = dynamic_cast<SolidColorBrush^>(resources->Lookup(key));
        if (brush == nullptr) return false;
        brush->Color = color;
        return true;
    }
    catch (Exception^)
    {
        return false;
    }
}

App::App()
    : m_uiSettings(nullptr),
      m_dispatcher(nullptr),
      m_initialized(false)
{
    InitializeComponent();

    Suspending += ref new SuspendingEventHandler(this, &App::OnSuspending);
    Resuming += ref new EventHandler<Object^>(this, &App::OnResuming);
}

void App::UpdateRequestedTheme()
{
    if (m_uiSettings == nullptr) return;

    try
    {
        Color background = m_uiSettings->GetColorValue(UIColorType::Background);
        Color foreground = m_uiSettings->GetColorValue(UIColorType::Foreground);
        double bgLum = ColorLuminance(background);
        double fgLum = ColorLuminance(foreground);
        bool dark = bgLum < fgLum;
        if (std::fabs(bgLum - fgLum) < 0.01) dark = bgLum < 0.5;

        ApplicationTheme theme = dark ? ApplicationTheme::Dark : ApplicationTheme::Light;
        this->RequestedTheme = theme;
    }
    catch (Exception^)
    {
    }
}

void App::ApplyThemeColors()
{
    if (m_uiSettings == nullptr || Resources == nullptr) return;

    try
    {
        Color background = m_uiSettings->GetColorValue(UIColorType::Background);
        Color foreground = m_uiSettings->GetColorValue(UIColorType::Foreground);
        Color accent = m_uiSettings->GetColorValue(UIColorType::Accent);

        background.A = 255;
        foreground.A = 255;
        accent.A = 255;

        double bgLum = ColorLuminance(background);
        double fgLum = ColorLuminance(foreground);
        bool dark = bgLum < fgLum;
        if (std::fabs(bgLum - fgLum) < 0.01) dark = bgLum < 0.5;

        Color chrome = BlendColor(background, foreground, dark ? 0.07 : 0.05);
        Color card = BlendColor(background, foreground, dark ? 0.04 : 0.03);
        Color hover = BlendColor(background, foreground, 0.14);
        Color secondary = BlendColor(foreground, background, 0.30);
        Color divider = BlendColor(background, foreground, 0.22);
        divider.A = 0x33;
        Color accentForeground = ColorLuminance(accent) > 0.55 ? MakeColor(255, 0, 0, 0) : MakeColor(255, 255, 255, 255);

        TrySetBrushColor(Resources, "AppBackgroundBrush", background);
        TrySetBrushColor(Resources, "AppSidebarBrush", chrome);
        TrySetBrushColor(Resources, "AppCardBrush", card);
        TrySetBrushColor(Resources, "AppHoverBrush", hover);
        TrySetBrushColor(Resources, "AppForegroundBrush", foreground);
        TrySetBrushColor(Resources, "AppSecondaryTextBrush", secondary);
        TrySetBrushColor(Resources, "AppDividerBrush", divider);
        TrySetBrushColor(Resources, "AppAccentBrush", accent);
        TrySetBrushColor(Resources, "AppAccentForegroundBrush", accentForeground);

        if (m_initialized)
        {
            try
            {
                this->RequestedTheme = dark ? ApplicationTheme::Dark : ApplicationTheme::Light;
            }
            catch (Exception^)
            {
            }
        }
    }
    catch (Exception^)
    {
    }
}

void App::OnColorValuesChanged(UISettings^ sender, Object^ args)
{
    CoreDispatcher^ dispatcher = m_dispatcher;
    if (dispatcher == nullptr) return;

    dispatcher->RunAsync(CoreDispatcherPriority::Normal, ref new DispatchedHandler([this]()
    {
        ApplyThemeColors();
    }));
}

void App::OnLaunched(LaunchActivatedEventArgs^ e)
{
    CoreWindow^ coreWindow = CoreWindow::GetForCurrentThread();
    if (coreWindow != nullptr)
    {
        m_dispatcher = coreWindow->Dispatcher;
    }

    // Start the engine log before navigating so UI startup problems are recorded.
    try
    {
        StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
        if (localFolder != nullptr)
        {
            std::string logPath = Utf8FromString(localFolder->Path) + "\\butterscotch.log";
            win10mobileSetActiveLogFile(logPath.c_str());
        }
    }
    catch (Exception^)
    {
    }

    win10mobileLogMessage("App: OnLaunched");
    win10mobileLogMessage("App: initializing UI theme");

    try
    {
        m_uiSettings = ref new UISettings();
        UpdateRequestedTheme();
        m_initialized = true;
        ApplyThemeColors();
        m_uiSettings->ColorValuesChanged +=
            ref new TypedEventHandler<UISettings^, Object^>(this, &App::OnColorValuesChanged);
        win10mobileLogMessage("App: UI theme initialized");
    }
    catch (Exception^)
    {
        m_uiSettings = nullptr;
        win10mobileLogMessage("App: UI theme initialization failed");
    }

    auto rootFrame = dynamic_cast<Frame^>(Window::Current->Content);

    if (rootFrame == nullptr)
    {
        win10mobileLogMessage("App: creating root frame");
        rootFrame = ref new Frame();
        rootFrame->NavigationFailed +=
            ref new NavigationFailedEventHandler(this, &App::OnNavigationFailed);

        win10mobileLogMessage("App: navigating to MainPage");
        rootFrame->Navigate(TypeName(MainPage::typeid), e->Arguments);
        Window::Current->Content = rootFrame;
    }

    Window::Current->Activate();
    win10mobileLogMessage("App: activated");
}

void App::OnSuspending(Object^ sender, SuspendingEventArgs^ e)
{
    if (MainPage::Current != nullptr)
    {
        MainPage::Current->SuspendForApp();
    }
}

void App::OnResuming(Object^ sender, Object^ args)
{
    if (MainPage::Current != nullptr)
    {
        MainPage::Current->ResumeForApp();
    }
}

void App::OnNavigationFailed(Object^ sender, NavigationFailedEventArgs^ e)
{
    win10mobileLogMessage("App: navigation failed");
    throw ref new FailureException("Failed to load Page " + e->SourcePageType.Name);
}
