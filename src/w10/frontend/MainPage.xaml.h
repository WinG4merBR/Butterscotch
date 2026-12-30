#pragma once

#include "MainPage.g.h"
#include "AngleContext.h"

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Butterscotch
{
    enum class InputEventKind
    {
        KeyDown,
        KeyUp,
        Character,
        MouseButtonDown,
        MouseButtonUp,
        GamepadConnected,
        GamepadDisconnected,
        GamepadButton,
        GamepadButtonValue,
        GamepadAxis
    };

    struct InputEvent
    {
        InputEventKind kind;
        int32_t a;
        int32_t b;
        float value;
    };

    struct LibraryGameEntry
    {
        std::wstring id;
        std::wstring name;
    };

    public ref class MainPage sealed
    {
    public:
        MainPage();

    private:
        // XAML / CoreWindow event handlers
        void OnPageLoaded(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnPageUnloaded(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnOpenGameClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnImportGameClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnRefreshLibraryClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnAboutCommandClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnGameItemClick(Platform::Object^ sender, Windows::UI::Xaml::Controls::ItemClickEventArgs^ e);
        void OnGameCardTapped(Platform::Object^ sender, Windows::UI::Xaml::Input::TappedRoutedEventArgs^ e);
        void OnDeleteGameClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnHamburgerClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnSidebarHomeTapped(Platform::Object^ sender, Windows::UI::Xaml::Input::TappedRoutedEventArgs^ e);
        void OnSidebarImportTapped(Platform::Object^ sender, Windows::UI::Xaml::Input::TappedRoutedEventArgs^ e);
        void OnSidebarAboutTapped(Platform::Object^ sender, Windows::UI::Xaml::Input::TappedRoutedEventArgs^ e);
        void OnGamePanelPointerPressed(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);
        void OnGamePanelPointerMoved(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);
        void OnGamePanelPointerReleased(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);
        void OnGamePanelPointerCanceled(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);
        void OnGamePanelPointerCaptureLost(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);
        void OnGamePanelSizeChanged(Platform::Object^ sender, Windows::UI::Xaml::SizeChangedEventArgs^ e);
        void OnGamePanelCompositionScaleChanged(Windows::UI::Xaml::Controls::SwapChainPanel^ sender, Platform::Object^ args);
        void OnVirtualButtonPressed(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);
        void OnVirtualButtonReleased(Platform::Object^ sender, Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);
        void OnWindowSizeChanged(Windows::UI::Core::CoreWindow^ sender, Windows::UI::Core::WindowSizeChangedEventArgs^ args);
        void OnWindowVisibilityChanged(Windows::UI::Core::CoreWindow^ sender, Windows::UI::Core::VisibilityChangedEventArgs^ args);
        void OnBackRequested(Platform::Object^ sender, Windows::UI::Core::BackRequestedEventArgs^ e);
        void OnKeyDown(Windows::UI::Core::CoreWindow^ sender, Windows::UI::Core::KeyEventArgs^ e);
        void OnKeyUp(Windows::UI::Core::CoreWindow^ sender, Windows::UI::Core::KeyEventArgs^ e);
        void OnCharacterReceived(Windows::UI::Core::CoreWindow^ sender, Windows::UI::Core::CharacterReceivedEventArgs^ e);
        void OnPauseResumeClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnPauseOpenClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnPauseToggleControlsClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnPauseStopClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnPauseQuitClicked(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);
        void OnRendering(Platform::Object^ sender, Platform::Object^ e);

        // Game lifecycle
        void PickGame();
        void LoadLibrary();
        void SaveLibrary();
        void RefreshLibraryUi();
        void UpdateMemoryUsage();
        bool StartLibraryGame(const std::wstring& id, const std::wstring& name);
        void StartLibraryGameDeferred(const std::wstring& id, const std::wstring& name);
        void ShowLoading(Platform::String^ message);
        void HideLoading();
        void ShowLibraryHome();
        void ShowAbout();
        void OpenSidebar();
        void CloseSidebar();
        void UpdateSidebarSelection(int selected);
        void UpdateLiveTile(Platform::String^ gameName);
        bool StartGame(Platform::String^ dataWinPath, Platform::String^ savesPath);
        void StopGame(Platform::String^ message);
        void ShowWelcome(Platform::String^ message);
        void ShowPauseMenu();
        void HidePauseMenu();
        void UpdateGameUiVisibility();
        void UpdateTouchControlsLayout();

        // Input
        void PushEvent(InputEventKind kind, int32_t a, int32_t b, float value);
        void ProcessInputQueue();
        void PollGamepads();
        void ResetGamepadState();
        void ReleaseHeldInput();
        void HandleAction(const std::wstring& action, bool down);
        void UpdateCursorFromPointer(Windows::UI::Xaml::Input::PointerRoutedEventArgs^ e);

        // State
        AngleContext^ m_angle;
        bool m_eglReady;
        bool m_eventsSubscribed;
        bool m_running;
        bool m_pauseMenuVisible;
        bool m_suspended;
        bool m_touchControlsVisible;
        bool m_loading;
        bool m_libraryLoading;
        bool m_hasGamePointer;
        uint32_t m_activePointerId;
        float m_cursorX;
        float m_cursorY;
        uint64_t m_lastTickNanos;
        uint64_t m_nextTickNanos;
        std::vector<InputEvent> m_inputQueue;
        std::map<uint32_t, std::wstring> m_buttonPointers;
        std::vector<Windows::Gaming::Input::Gamepad^> m_gamepads;
        std::vector<bool> m_gamepadConnected;
        std::vector<uint32_t> m_gamepadButtons;
        std::vector<std::array<float, 4>> m_gamepadAxes;
        std::vector<std::array<bool, 2>> m_gamepadTriggerDown;
        std::vector<std::array<float, 2>> m_gamepadTriggerValue;
        std::vector<LibraryGameEntry> m_library;
        std::wstring m_currentGameId;
        std::wstring m_currentGameName;

    internal:
        static MainPage^ Current;
        void SuspendForApp();
        void ResumeForApp();
    };
}
