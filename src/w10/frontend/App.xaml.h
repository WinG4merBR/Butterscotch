#pragma once

#include "App.g.h"

namespace Butterscotch
{
    ref class App sealed
    {
    protected:
        virtual void OnLaunched(Windows::ApplicationModel::Activation::LaunchActivatedEventArgs^ e) override;

    internal:
        App();

    private:
        void OnSuspending(Platform::Object^ sender, Windows::ApplicationModel::SuspendingEventArgs^ e);
        void OnResuming(Platform::Object^ sender, Platform::Object^ args);
        void OnNavigationFailed(Platform::Object^ sender, Windows::UI::Xaml::Navigation::NavigationFailedEventArgs^ e);
        void OnColorValuesChanged(Windows::UI::ViewManagement::UISettings^ sender, Platform::Object^ args);
        void ApplyThemeColors();
        void UpdateRequestedTheme();

        Windows::UI::ViewManagement::UISettings^ m_uiSettings;
        Windows::UI::Core::CoreDispatcher^ m_dispatcher;
        bool m_initialized;
    };
}
