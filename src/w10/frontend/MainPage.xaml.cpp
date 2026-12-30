#include "pch.h"
#include "MainPage.xaml.h"

#include "../butterscotch_win10mobile.h"

#include <cstdio>
#include <memory>

using namespace Butterscotch;
using namespace concurrency;
using namespace Platform;
using namespace Windows::ApplicationModel;
using namespace Windows::Data::Json;
using namespace Windows::Data::Xml::Dom;
using namespace Windows::Foundation;
using namespace Windows::Gaming::Input;
using namespace Windows::Storage;
using namespace Windows::Storage::Pickers;
using namespace Windows::System;
using namespace Windows::UI::Core;
using namespace Windows::UI::Input;
using namespace Windows::UI::Notifications;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Media;

MainPage^ MainPage::Current = nullptr;

#define WIN10MOBILE_GAMEPAD_SLOTS 16

// ===[ Helpers ]===

static uint64_t NowNanos()
{
    static LARGE_INTEGER frequency = {};
    if (frequency.QuadPart <= 0)
    {
        QueryPerformanceFrequency(&frequency);
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    if (frequency.QuadPart <= 0)
        return 0;
    return (uint64_t)((double)counter.QuadPart * 1000000000.0 / (double)frequency.QuadPart);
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

static std::wstring WideFromUtf8(const char* value)
{
    if (value == nullptr || value[0] == '\0')
        return std::wstring();

    int size = MultiByteToWideChar(CP_UTF8, 0, value, -1, nullptr, 0);
    if (size <= 0)
        return std::wstring();

    std::wstring result((size_t)size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value, -1, &result[0], size);
    result.resize(std::wcslen(result.c_str()));
    return result;
}

static Thickness MakeThickness(double left, double top, double right, double bottom)
{
    Thickness t;
    t.Left = left;
    t.Top = top;
    t.Right = right;
    t.Bottom = bottom;
    return t;
}

static CornerRadius MakeCornerRadius(double radius)
{
    CornerRadius c;
    c.TopLeft = radius;
    c.TopRight = radius;
    c.BottomRight = radius;
    c.BottomLeft = radius;
    return c;
}

static bool EndsWithZip(const std::wstring& name)
{
    if (name.size() < 4) return false;
    wchar_t c0 = name[name.size() - 4];
    wchar_t c1 = name[name.size() - 3];
    wchar_t c2 = name[name.size() - 2];
    wchar_t c3 = name[name.size() - 1];
    if (c0 != L'.') return false;
    c1 = (c1 >= L'A' && c1 <= L'Z') ? (c1 + 32) : c1;
    c2 = (c2 >= L'A' && c2 <= L'Z') ? (c2 + 32) : c2;
    c3 = (c3 >= L'A' && c3 <= L'Z') ? (c3 + 32) : c3;
    return c1 == L'z' && c2 == L'i' && c3 == L'p';
}

static String^ EscapeXml(String^ value)
{
    if (value == nullptr) return "";
    std::wstring out;
    out.reserve(value->Length());
    const wchar_t* p = value->Data();
    for (; *p; p++)
    {
        switch (*p)
        {
            case L'&': out += L"&amp;"; break;
            case L'<': out += L"&lt;"; break;
            case L'>': out += L"&gt;"; break;
            case L'"': out += L"&quot;"; break;
            case L'\'': out += L"&apos;"; break;
            default: out.push_back(*p); break;
        }
    }
    return ref new String(out.c_str());
}

static std::string LocalFolderPathUtf8(const std::wstring& child)
{
    StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
    if (localFolder == nullptr)
        return std::string();

    std::wstring full(localFolder->Path->Data());
    if (!full.empty() && full[full.size() - 1] != L'\\')
        full.push_back(L'\\');
    full += child;
    return Utf8FromString(ref new String(full.c_str()));
}

static String^ FormatMemoryUsage(uint64_t bytes)
{
    wchar_t buffer[64];
    if (bytes >= 1024ULL * 1024ULL * 1024ULL)
        swprintf_s(buffer, _countof(buffer), L"Memory: %.2f GB", (double)bytes / (1024.0 * 1024.0 * 1024.0));
    else if (bytes >= 1024ULL * 1024ULL)
        swprintf_s(buffer, _countof(buffer), L"Memory: %.1f MB", (double)bytes / (1024.0 * 1024.0));
    else if (bytes >= 1024ULL)
        swprintf_s(buffer, _countof(buffer), L"Memory: %.1f KB", (double)bytes / 1024.0);
    else
        swprintf_s(buffer, _countof(buffer), L"Memory: %llu B", (unsigned long long)bytes);
    return ref new String(buffer);
}

static std::map<std::wstring, std::wstring> ParseLibraryNames(String^ jsonText)
{
    std::map<std::wstring, std::wstring> names;
    if (jsonText == nullptr || jsonText->IsEmpty())
        return names;

    try
    {
        JsonObject^ root = JsonObject::Parse(jsonText);
        if (!root->HasKey("games"))
            return names;
        JsonArray^ arr = root->GetNamedArray("games");
        for (uint32_t i = 0; i < arr->Size; i++)
        {
            JsonObject^ g = dynamic_cast<JsonObject^>(arr->GetAt(i));
            if (g == nullptr || !g->HasKey("id") || !g->HasKey("name"))
                continue;

            String^ id = g->GetNamedString("id");
            String^ name = g->GetNamedString("name");
            if (id == nullptr || name == nullptr || id->IsEmpty())
                continue;

            names[std::wstring(id->Data())] = std::wstring(name->Data());
        }
    }
    catch (Exception^)
    {
        names.clear();
    }
    return names;
}

static task<String^> ReadStorageFileTextAsync(StorageFolder^ folder, String^ name)
{
    if (folder == nullptr || name == nullptr)
        return create_task([]() -> String^ { return nullptr; });

    return create_task(folder->TryGetItemAsync(name)).then(
        [](task<IStorageItem^> lookupTask) -> task<String^>
    {
        IStorageItem^ item = nullptr;
        try { item = lookupTask.get(); } catch (...) { item = nullptr; }
        StorageFile^ file = dynamic_cast<StorageFile^>(item);
        if (file == nullptr)
            return create_task([]() -> String^ { return nullptr; });
        return create_task(FileIO::ReadTextAsync(file));
    });
}

static task<void> WriteStorageFileTextAsync(StorageFolder^ folder, String^ name, String^ text)
{
    if (folder == nullptr || name == nullptr || text == nullptr)
        return create_task([]() {});

    return create_task(folder->CreateFileAsync(name, CreationCollisionOption::ReplaceExisting)).then(
        [text](task<StorageFile^> createFileTask) -> task<void>
    {
        StorageFile^ file = nullptr;
        try { file = createFileTask.get(); } catch (...) { file = nullptr; }
        if (file == nullptr)
            return create_task([]() {});
        return create_task(FileIO::WriteTextAsync(file, text));
    });
}

static task<void> CollectGameFoldersAsync(
    Windows::Foundation::Collections::IVectorView<StorageFolder^>^ folders,
    uint32_t index,
    std::shared_ptr<std::map<std::wstring, std::wstring>> names,
    std::shared_ptr<std::vector<LibraryGameEntry>> entries)
{
    if (folders == nullptr || index >= folders->Size)
        return create_task([]() {});

    StorageFolder^ folder = folders->GetAt(index);
    if (folder == nullptr)
        return CollectGameFoldersAsync(folders, index + 1, names, entries);

    std::string dataWinPath = Utf8FromString(folder->Path + "\\data.win");
    if (!win10mobileValidateDataWin(dataWinPath.c_str()))
        return CollectGameFoldersAsync(folders, index + 1, names, entries);

    auto entry = std::make_shared<LibraryGameEntry>();
    entry->id.assign(folder->Name->Data());
    auto found = names->find(entry->id);
    bool hasName = found != names->end() && !found->second.empty();
    if (hasName)
        entry->name = found->second;
    else
        entry->name = entry->id;

    return ReadStorageFileTextAsync(folder, "name.txt").then(
        [folders, index, names, entries, entry, hasName, dataWinPath](task<String^> nameTask) -> task<void>
    {
        String^ sidecarName = nullptr;
        try { sidecarName = nameTask.get(); } catch (...) { sidecarName = nullptr; }
        bool sidecarHasName = false;
        if (sidecarName != nullptr)
        {
            std::wstring trimmed(sidecarName->Data());
            while (!trimmed.empty() && (trimmed.back() == L'\r' || trimmed.back() == L'\n'))
                trimmed.pop_back();
            if (!trimmed.empty())
            {
                entry->name = trimmed;
                sidecarHasName = true;
            }
        }
        if (!sidecarHasName && !hasName)
        {
            char displayName[512];
            if (win10mobileGetGameDisplayName(dataWinPath.c_str(), displayName, (int32_t)sizeof(displayName)))
            {
                std::wstring wideName = WideFromUtf8(displayName);
                if (!wideName.empty())
                    entry->name = wideName;
            }
        }
        entries->push_back(*entry);
        return CollectGameFoldersAsync(folders, index + 1, names, entries);
    });
}

static task<void> DeleteStorageFolderTask(StorageFolder^ parent, String^ name)
{
    if (parent == nullptr || name == nullptr)
        return create_task([]() {});

    return create_task(parent->TryGetItemAsync(name)).then(
        [](task<IStorageItem^> lookupTask) -> task<void>
    {
        IStorageItem^ item = nullptr;
        try { item = lookupTask.get(); } catch (...) { item = nullptr; }
        StorageFolder^ folder = dynamic_cast<StorageFolder^>(item);
        if (folder == nullptr)
            return create_task([]() {});
        return create_task(folder->DeleteAsync(StorageDeleteOption::PermanentDelete));
    }).then([](task<void> deleteTask)
    {
        try { deleteTask.get(); } catch (...) {}
    });
}

static int32_t VirtualKeyToGml(VirtualKey key)
{
    int32_t vk = static_cast<int32_t>(key);

    if ((vk >= 48 && vk <= 57) || (vk >= 65 && vk <= 90) || (vk >= 112 && vk <= 123))
        return vk;

    switch (key)
    {
        case VirtualKey::Back: return 8;
        case VirtualKey::Tab: return 9;
        case VirtualKey::Enter: return 13;
        case VirtualKey::Shift: return 16;
        case VirtualKey::Control: return 17;
        case VirtualKey::Menu: return 18;
        case VirtualKey::Escape: return 27;
        case VirtualKey::Space: return 32;
        case VirtualKey::PageUp: return 33;
        case VirtualKey::PageDown: return 34;
        case VirtualKey::End: return 35;
        case VirtualKey::Home: return 36;
        case VirtualKey::Left: return 37;
        case VirtualKey::Up: return 38;
        case VirtualKey::Right: return 39;
        case VirtualKey::Down: return 40;
        case VirtualKey::Insert: return 45;
        case VirtualKey::Delete: return 46;
        default: return -1;
    }
}

// ===[ Lifecycle ]===

MainPage::MainPage()
{
    InitializeComponent();
    win10mobileLogMessage("MainPage: InitializeComponent ok");

    MainPage::Current = this;

    m_angle = nullptr;
    m_eglReady = false;
    m_eventsSubscribed = false;
    m_running = false;
    m_pauseMenuVisible = false;
    m_suspended = false;
    m_touchControlsVisible = true;
    m_loading = false;
    m_libraryLoading = false;
    m_hasGamePointer = false;
    m_activePointerId = 0;
    m_cursorX = 0.5f;
    m_cursorY = 0.5f;
    m_lastTickNanos = 0;
    m_nextTickNanos = 0;

    m_gamepads.resize(WIN10MOBILE_GAMEPAD_SLOTS);
    m_gamepadConnected.assign(WIN10MOBILE_GAMEPAD_SLOTS, false);
    m_gamepadButtons.assign(WIN10MOBILE_GAMEPAD_SLOTS, 0);
    m_gamepadAxes.resize(WIN10MOBILE_GAMEPAD_SLOTS);
    m_gamepadTriggerDown.resize(WIN10MOBILE_GAMEPAD_SLOTS);
    m_gamepadTriggerValue.resize(WIN10MOBILE_GAMEPAD_SLOTS);
    ResetGamepadState();

    LibraryShell->Visibility = Windows::UI::Xaml::Visibility::Visible;
    LibraryShell->IsPaneOpen = false;
    PauseMenu->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    TouchControls->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    LoadingOverlay->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    LoadingRing->IsActive = false;
    EmptyState->Visibility = Windows::UI::Xaml::Visibility::Visible;
    AboutContent->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    StatusText->Text = "";
}

void MainPage::OnPageLoaded(Object^ sender, RoutedEventArgs^ e)
{
    win10mobileLogMessage("MainPage: Loaded");

    auto values = ApplicationData::Current->LocalSettings->Values;
    if (values->HasKey("TouchControlsVisible"))
    {
        String^ stored = dynamic_cast<String^>(values->Lookup("TouchControlsVisible"));
        if (stored != nullptr)
            m_touchControlsVisible = (stored == "true");
    }

    if (!m_eventsSubscribed)
    {
        CoreWindow^ window = CoreWindow::GetForCurrentThread();
        if (window != nullptr)
        {
            window->SizeChanged += ref new TypedEventHandler<CoreWindow^, WindowSizeChangedEventArgs^>(this, &MainPage::OnWindowSizeChanged);
            window->VisibilityChanged += ref new TypedEventHandler<CoreWindow^, VisibilityChangedEventArgs^>(this, &MainPage::OnWindowVisibilityChanged);
            window->KeyDown += ref new TypedEventHandler<CoreWindow^, KeyEventArgs^>(this, &MainPage::OnKeyDown);
            window->KeyUp += ref new TypedEventHandler<CoreWindow^, KeyEventArgs^>(this, &MainPage::OnKeyUp);
            window->CharacterReceived += ref new TypedEventHandler<CoreWindow^, CharacterReceivedEventArgs^>(this, &MainPage::OnCharacterReceived);
        }

        SystemNavigationManager^ navigation = SystemNavigationManager::GetForCurrentView();
        if (navigation != nullptr)
        {
            navigation->BackRequested += ref new EventHandler<BackRequestedEventArgs^>(this, &MainPage::OnBackRequested);
            navigation->AppViewBackButtonVisibility = AppViewBackButtonVisibility::Collapsed;
        }

        CompositionTarget::Rendering += ref new EventHandler<Object^>(this, &MainPage::OnRendering);
        m_eventsSubscribed = true;
    }

    UpdateTouchControlsLayout();
    win10mobileLogMessage("MainPage: ANGLE init start");

    m_angle = ref new AngleContext();
    m_eglReady = m_angle->Initialize(GamePanel);
    if (!m_eglReady)
    {
        win10mobileLogMessage("MainPage: ANGLE init failed");
        ShowWelcome("ANGLE could not be initialized. Make sure libEGL.dll and libGLESv2.dll are packaged with the app.");
        return;
    }
    win10mobileLogMessage("MainPage: ANGLE init ok");

    StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
    if (localFolder == nullptr)
    {
        win10mobileLogMessage("MainPage: LocalFolder null");
        ShowWelcome("Local storage is unavailable.");
        return;
    }

    win10mobileLogMessage("MainPage: loading library");
    LoadLibrary();
    win10mobileLogMessage("MainPage: Loaded complete");
}

void MainPage::OnPageUnloaded(Object^ sender, RoutedEventArgs^ e)
{
    HideLoading();
    ReleaseHeldInput();

    if (m_running)
    {
        win10mobileStopRunner();
        m_running = false;
    }

    if (m_angle != nullptr)
    {
        m_angle->Shutdown();
        m_angle = nullptr;
    }
    m_eglReady = false;

    if (MainPage::Current == this)
        MainPage::Current = nullptr;
}

void MainPage::SuspendForApp()
{
    m_suspended = true;
    ReleaseHeldInput();
    win10mobileSuspendAudio();
}

void MainPage::ResumeForApp()
{
    m_suspended = false;
    if (m_running)
    {
        win10mobileResumeAudio();
    }
    m_lastTickNanos = NowNanos();
    m_nextTickNanos = m_lastTickNanos;
}

// ===[ Game selection and lifecycle ]===

void MainPage::PickGame()
{
    if (m_loading)
        return;

    if (!m_eglReady || m_angle == nullptr)
    {
        StatusText->Text = "ANGLE is not initialized.";
        return;
    }

    FileOpenPicker^ picker = ref new FileOpenPicker();
    picker->SuggestedStartLocation = PickerLocationId::DocumentsLibrary;
    picker->FileTypeFilter->Append(".zip");

    create_task(picker->PickSingleFileAsync()).then([this](StorageFile^ file)
    {
        if (file == nullptr)
            return;

        if (m_running)
        {
            win10mobileStopRunner();
            m_running = false;
        }
        ReleaseHeldInput();
        m_pauseMenuVisible = false;
        ShowWelcome("");
        ShowLoading("Importing game...");
        StatusText->Text = "Importing game zip...";

        StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
        if (localFolder == nullptr)
        {
            ShowWelcome("Local storage is unavailable.");
            return;
        }

        std::wstring zipName(file->Name->Data());
        if (EndsWithZip(zipName))
            zipName.resize(zipName.size() - 4);
        if (zipName.empty())
            zipName = L"Game";

        long long ticks = (long long)std::chrono::system_clock::now().time_since_epoch().count();
        std::wstring newId = L"game_" + std::to_wstring(ticks);
        String^ newIdStr = ref new String(newId.c_str());
        String^ tempZipName = "import_" + newIdStr + ".zip";

        create_task(file->CopyAsync(localFolder, tempZipName, NameCollisionOption::ReplaceExisting)).then(
            [this, localFolder, newId, zipName, newIdStr](StorageFile^ copiedZip)
        {
            if (copiedZip == nullptr)
            {
                ShowWelcome("Failed to copy the zip into app storage.");
                return;
            }

            LoadingText->Text = "Extracting game...";
            StatusText->Text = "Extracting game zip...";
            win10mobileLogMessage("MainPage: extracting game zip");
            create_task(localFolder->CreateFolderAsync("games", CreationCollisionOption::OpenIfExists)).then(
                [this, localFolder, copiedZip, newId, zipName, newIdStr](StorageFolder^ gamesFolder)
            {
                if (gamesFolder == nullptr)
                {
                    ShowWelcome("Could not create the games folder in app storage.");
                    return;
                }

                std::string zipPath = Utf8FromString(copiedZip->Path);
                std::string destPath = Utf8FromString(gamesFolder->Path) + "\\" + Utf8FromString(newIdStr);
                std::string dataWinPath = destPath + "\\data.win";

                create_task([zipPath, destPath]() -> bool
                {
                    return win10mobileExtractZip(zipPath.c_str(), destPath.c_str());
                }).then([this, copiedZip, gamesFolder, newId, newIdStr, zipName, dataWinPath](bool ok)
                {
                    create_task(copiedZip->DeleteAsync(StorageDeleteOption::PermanentDelete)).then([](task<void> t)
                    {
                        try { t.get(); } catch (...) {}
                    });

                    if (!ok || !win10mobileValidateDataWin(dataWinPath.c_str()))
                    {
                        ShowWelcome("Failed to extract a valid game zip (no data.win found).");
                        return;
                    }

                    LibraryGameEntry entry;
                    entry.id = newId;
                    entry.name = zipName;
                    String^ nameStr = ref new String(zipName.c_str());

                    create_task(gamesFolder->GetFolderAsync(newIdStr)).then(
                        [nameStr](task<StorageFolder^> folderTask) -> task<void>
                    {
                        StorageFolder^ gameFolder = nullptr;
                        try { gameFolder = folderTask.get(); } catch (...) { gameFolder = nullptr; }
                        if (gameFolder == nullptr)
                            return create_task([]() {});
                        return WriteStorageFileTextAsync(gameFolder, "name.txt", nameStr);
                    }).then([this, entry](task<void> sidecarTask)
                    {
                        try { sidecarTask.get(); } catch (...) {}
                        m_library.push_back(entry);
                        SaveLibrary();
                        RefreshLibraryUi();
                        StartLibraryGameDeferred(entry.id, entry.name);
                    }, task_continuation_context::use_current());
                }, task_continuation_context::use_current());
            }, task_continuation_context::use_current());
        }, task_continuation_context::use_current());
    }, task_continuation_context::use_current());
}

void MainPage::LoadLibrary()
{
    if (m_libraryLoading)
        return;

    m_libraryLoading = true;
    m_library.clear();

    StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
    if (localFolder == nullptr)
    {
        m_libraryLoading = false;
        RefreshLibraryUi();
        return;
    }

    String^ legacyJson = nullptr;
    auto values = ApplicationData::Current->LocalSettings->Values;
    if (values != nullptr && values->HasKey("GameLibrary"))
        legacyJson = dynamic_cast<String^>(values->Lookup("GameLibrary"));

    auto entries = std::make_shared<std::vector<LibraryGameEntry>>();

    create_task(ReadStorageFileTextAsync(localFolder, "library.json")).then(
        [localFolder, legacyJson, entries](task<String^> jsonTask) -> task<void>
    {
        String^ jsonText = nullptr;
        try { jsonText = jsonTask.get(); } catch (...) { jsonText = nullptr; }
        if (jsonText == nullptr || jsonText->IsEmpty())
            jsonText = legacyJson;

        auto names = std::make_shared<std::map<std::wstring, std::wstring>>(ParseLibraryNames(jsonText));

        return create_task(localFolder->TryGetItemAsync("games")).then(
            [names, entries](task<IStorageItem^> lookupTask) -> task<void>
        {
            IStorageItem^ item = nullptr;
            try { item = lookupTask.get(); } catch (...) { item = nullptr; }
            StorageFolder^ gamesFolder = dynamic_cast<StorageFolder^>(item);
            if (gamesFolder == nullptr)
                return create_task([]() {});

            return create_task(gamesFolder->GetFoldersAsync()).then(
                [names, entries](Windows::Foundation::Collections::IVectorView<StorageFolder^>^ folders) -> task<void>
            {
                return CollectGameFoldersAsync(folders, 0, names, entries);
            });
        });
    }).then([this, entries](task<void> loadTask)
    {
        try { loadTask.get(); } catch (...) {}
        m_libraryLoading = false;
        m_library = *entries;
        RefreshLibraryUi();
        SaveLibrary();
        if (!m_running && !m_loading)
            ShowWelcome(m_library.empty() ? "Tap + to import a game .zip" : "");
    }, task_continuation_context::use_current());
}

void MainPage::SaveLibrary()
{
    JsonObject^ root = ref new JsonObject();
    JsonArray^ arr = ref new JsonArray();

    for (auto const& game : m_library)
    {
        JsonObject^ g = ref new JsonObject();
        g->SetNamedValue("id", JsonValue::CreateStringValue(ref new String(game.id.c_str())));
        g->SetNamedValue("name", JsonValue::CreateStringValue(ref new String(game.name.c_str())));
        arr->Append(g);
    }

    root->SetNamedValue("games", arr);

    StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
    if (localFolder == nullptr)
        return;

    WriteStorageFileTextAsync(localFolder, "library.json", root->Stringify()).then([](task<void> writeTask)
    {
        try { writeTask.get(); } catch (...) {}
    });
}

void MainPage::RefreshLibraryUi()
{
    GamesList->Items->Clear();

    Brush^ accent = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppAccentBrush"));
    Brush^ accentFg = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppAccentForegroundBrush"));
    Brush^ foreground = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppForegroundBrush"));
    Brush^ secondary = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppSecondaryTextBrush"));
    Brush^ card = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppCardBrush"));

    for (auto const& game : m_library)
    {
        String^ idStr = ref new String(game.id.c_str());
        String^ nameStr = ref new String(game.name.c_str());

        Border^ cardBorder = ref new Border();
        cardBorder->Background = card;
        cardBorder->CornerRadius = MakeCornerRadius(10);
        cardBorder->Padding = MakeThickness(12, 10, 8, 10);
        cardBorder->Tag = idStr;
        cardBorder->Tapped += ref new TappedEventHandler(this, &MainPage::OnGameCardTapped);

        Grid^ row = ref new Grid();
        ColumnDefinition^ colIcon = ref new ColumnDefinition();
        colIcon->Width = GridLength(48);
        ColumnDefinition^ colText = ref new ColumnDefinition();
        colText->Width = GridLength(1, GridUnitType::Star);
        ColumnDefinition^ colDelete = ref new ColumnDefinition();
        colDelete->Width = GridLength(44);
        row->ColumnDefinitions->Append(colIcon);
        row->ColumnDefinitions->Append(colText);
        row->ColumnDefinitions->Append(colDelete);

        Border^ iconBorder = ref new Border();
        iconBorder->Width = 40;
        iconBorder->Height = 40;
        iconBorder->CornerRadius = MakeCornerRadius(20);
        iconBorder->Background = accent;
        FontIcon^ icon = ref new FontIcon();
        icon->Glyph = L"\uE7FC";
        icon->FontSize = 20;
        icon->Foreground = accentFg;
        icon->HorizontalAlignment = Windows::UI::Xaml::HorizontalAlignment::Center;
        icon->VerticalAlignment = Windows::UI::Xaml::VerticalAlignment::Center;
        iconBorder->Child = icon;
        Grid::SetColumn(iconBorder, 0);
        row->Children->Append(iconBorder);

        StackPanel^ textPanel = ref new StackPanel();
        textPanel->VerticalAlignment = Windows::UI::Xaml::VerticalAlignment::Center;
        textPanel->Margin = MakeThickness(12, 0, 8, 0);
        TextBlock^ nameText = ref new TextBlock();
        nameText->Text = nameStr;
        nameText->FontSize = 18;
        nameText->Foreground = foreground;
        nameText->TextTrimming = TextTrimming::CharacterEllipsis;
        TextBlock^ subText = ref new TextBlock();
        subText->Text = "Tap to play";
        subText->FontSize = 12;
        subText->Foreground = secondary;
        textPanel->Children->Append(nameText);
        textPanel->Children->Append(subText);
        Grid::SetColumn(textPanel, 1);
        row->Children->Append(textPanel);

        Button^ deleteButton = ref new Button();
        deleteButton->Width = 40;
        deleteButton->Height = 40;
        deleteButton->Padding = MakeThickness(0, 0, 0, 0);
        Brush^ transparent = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppTransparentBrush"));
        deleteButton->Background = transparent;
        deleteButton->BorderThickness = MakeThickness(0, 0, 0, 0);
        deleteButton->Tag = idStr;
        FontIcon^ deleteIcon = ref new FontIcon();
        deleteIcon->Glyph = L"\uE74D";
        deleteIcon->FontSize = 16;
        deleteIcon->Foreground = secondary;
        deleteButton->Content = deleteIcon;
        deleteButton->Click += ref new RoutedEventHandler(this, &MainPage::OnDeleteGameClicked);
        Grid::SetColumn(deleteButton, 2);
        row->Children->Append(deleteButton);

        cardBorder->Child = row;

        ListViewItem^ item = ref new ListViewItem();
        item->Tag = idStr;
        item->HorizontalContentAlignment = Windows::UI::Xaml::HorizontalAlignment::Stretch;
        item->Padding = MakeThickness(4, 2, 4, 2);
        item->Content = cardBorder;
        GamesList->Items->Append(item);
    }

    EmptyState->Visibility = m_library.empty()
        ? Windows::UI::Xaml::Visibility::Visible
        : Windows::UI::Xaml::Visibility::Collapsed;

    UpdateMemoryUsage();
}

void MainPage::UpdateMemoryUsage()
{
    uint64_t total = 0;

    for (auto const& game : m_library)
    {
        std::string gamePath = LocalFolderPathUtf8(L"games\\" + game.id);
        if (!gamePath.empty())
            total += win10mobileGetDirectorySize(gamePath.c_str());

        std::string savesPath = LocalFolderPathUtf8(L"saves_" + game.id);
        if (!savesPath.empty())
            total += win10mobileGetDirectorySize(savesPath.c_str());
    }

    if (MemoryText != nullptr)
        MemoryText->Text = FormatMemoryUsage(total);
}

bool MainPage::StartLibraryGame(const std::wstring& id, const std::wstring& name)
{
    if (!m_eglReady || m_angle == nullptr)
    {
        ShowWelcome("ANGLE is not initialized.");
        return false;
    }

    StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
    if (localFolder == nullptr)
    {
        ShowWelcome("Local storage is unavailable.");
        return false;
    }

    String^ idStr = ref new String(id.c_str());
    String^ dataWinPath = localFolder->Path + "\\games\\" + idStr + "\\data.win";
    String^ savesPath = localFolder->Path + "\\saves_" + idStr;

    if (!StartGame(dataWinPath, savesPath))
        return false;

    m_currentGameId = id;
    m_currentGameName = name;
    String^ nameStr = ref new String(name.c_str());
    ApplicationData::Current->LocalSettings->Values->Insert("LastPlayedId", idStr);
    ApplicationData::Current->LocalSettings->Values->Insert("LastPlayedName", nameStr);
    UpdateLiveTile(nameStr);
    return true;
}

void MainPage::StartLibraryGameDeferred(const std::wstring& id, const std::wstring& name)
{
    ShowLoading("Starting game...");
    win10mobileLogMessage("MainPage: starting library game");

    std::wstring idCopy = id;
    std::wstring nameCopy = name;
    create_task([]()
    {
        ::Sleep(80);
    }).then([this, idCopy, nameCopy]()
    {
        if (!StartLibraryGame(idCopy, nameCopy))
            HideLoading();
    }, task_continuation_context::use_current());
}

void MainPage::ShowLoading(String^ message)
{
    m_loading = true;
    LoadingText->Text = message != nullptr ? message : "Loading...";
    LoadingRing->IsActive = true;
    LoadingOverlay->Visibility = Windows::UI::Xaml::Visibility::Visible;
}

void MainPage::HideLoading()
{
    m_loading = false;
    if (LoadingRing != nullptr)
        LoadingRing->IsActive = false;
    if (LoadingOverlay != nullptr)
        LoadingOverlay->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
}

bool MainPage::StartGame(String^ dataWinPath, String^ savesPath)
{
    if (!m_eglReady || m_angle == nullptr)
    {
        ShowWelcome("ANGLE is not initialized.");
        return false;
    }

    if (m_running)
    {
        win10mobileStopRunner();
        m_running = false;
    }

    if (!m_angle->MakeCurrent())
    {
        ShowWelcome("Could not activate the OpenGL ES context.");
        return false;
    }

    std::string utf8DataPath = Utf8FromString(dataWinPath);
    std::string utf8SavesPath = Utf8FromString(savesPath);

    if (!win10mobileValidateDataWin(utf8DataPath.c_str()))
    {
        ShowWelcome("The selected file is not a valid GameMaker: Studio WAD.");
        return false;
    }

    if (!win10mobileStartRunner(utf8DataPath.c_str(), utf8SavesPath.c_str(), WIN10MOBILE_OS_UWP))
    {
        ShowWelcome("Failed to start the game. The data.win could not be parsed.");
        return false;
    }

    HideLoading();
    m_running = true;
    m_pauseMenuVisible = false;
    m_suspended = false;
    m_hasGamePointer = false;
    m_activePointerId = 0;
    m_cursorX = 0.5f;
    m_cursorY = 0.5f;
    m_lastTickNanos = NowNanos();
    m_nextTickNanos = m_lastTickNanos;
    m_inputQueue.clear();
    m_buttonPointers.clear();
    ResetGamepadState();

    LibraryShell->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    LibraryShell->IsPaneOpen = false;
    PauseMenu->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    UpdateGameUiVisibility();
    return true;
}

void MainPage::StopGame(String^ message)
{
    ReleaseHeldInput();

    if (m_running)
    {
        win10mobileStopRunner();
        m_running = false;
    }

    m_pauseMenuVisible = false;
    m_currentGameId.clear();
    m_currentGameName.clear();
    m_inputQueue.clear();
    m_buttonPointers.clear();
    ResetGamepadState();
    ShowWelcome(message);
}

void MainPage::ShowWelcome(String^ message)
{
    HideLoading();
    LibraryShell->Visibility = Windows::UI::Xaml::Visibility::Visible;
    LibraryShell->IsPaneOpen = false;
    PauseMenu->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    TouchControls->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    LibraryContent->Visibility = Windows::UI::Xaml::Visibility::Visible;
    AboutContent->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    PageTitleText->Text = "Library";
    UpdateSidebarSelection(0);
    StatusText->Text = message != nullptr ? message : "";

    SystemNavigationManager^ navigation = SystemNavigationManager::GetForCurrentView();
    if (navigation != nullptr)
        navigation->AppViewBackButtonVisibility = AppViewBackButtonVisibility::Collapsed;
}

void MainPage::ShowLibraryHome()
{
    LibraryContent->Visibility = Windows::UI::Xaml::Visibility::Visible;
    AboutContent->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    PageTitleText->Text = "Library";
    UpdateSidebarSelection(0);
}

void MainPage::ShowAbout()
{
    LibraryContent->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    AboutContent->Visibility = Windows::UI::Xaml::Visibility::Visible;
    PageTitleText->Text = "About";
    UpdateSidebarSelection(2);
    CloseSidebar();
}

void MainPage::OpenSidebar()
{
    LibraryShell->IsPaneOpen = true;
    UpdateSidebarSelection(AboutContent->Visibility == Windows::UI::Xaml::Visibility::Visible ? 2 : 0);
}

void MainPage::CloseSidebar()
{
    LibraryShell->IsPaneOpen = false;
}

void MainPage::UpdateSidebarSelection(int selected)
{
    Brush^ accent = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppAccentBrush"));
    Brush^ accentFg = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppAccentForegroundBrush"));
    Brush^ foreground = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppForegroundBrush"));
    Brush^ transparent = dynamic_cast<Brush^>(Application::Current->Resources->Lookup("AppTransparentBrush"));

    SidebarHomeItem->Background = selected == 0 ? accent : transparent;
    SidebarHomeIcon->Foreground = selected == 0 ? accentFg : foreground;
    SidebarHomeText->Foreground = selected == 0 ? accentFg : foreground;

    SidebarImportItem->Background = transparent;
    SidebarImportIcon->Foreground = foreground;
    SidebarImportText->Foreground = foreground;

    SidebarAboutItem->Background = selected == 2 ? accent : transparent;
    SidebarAboutIcon->Foreground = selected == 2 ? accentFg : foreground;
    SidebarAboutText->Foreground = selected == 2 ? accentFg : foreground;
}

void MainPage::UpdateLiveTile(String^ gameName)
{
    if (gameName == nullptr || gameName->IsEmpty()) return;

    try
    {
        String^ escaped = EscapeXml(gameName);
        String^ xml = "<tile><visual branding=\"name\">"
            "<binding template=\"TileMedium\">"
            "<text hint-style=\"captionSubtle\">Last played</text>"
            "<text hint-style=\"subtitle\">" + escaped + "</text>"
            "</binding>"
            "<binding template=\"TileWide\">"
            "<text hint-style=\"captionSubtle\">Last played</text>"
            "<text hint-style=\"title\">" + escaped + "</text>"
            "</binding>"
            "</visual></tile>";

        XmlDocument^ doc = ref new XmlDocument();
        doc->LoadXml(xml);
        TileNotification^ notification = ref new TileNotification(doc);
        notification->Tag = "lastPlayed";
        TileUpdateManager::CreateTileUpdaterForApplication()->Update(notification);
    }
    catch (Exception^)
    {
    }
}

void MainPage::ShowPauseMenu()
{
    if (!m_running)
        return;

    m_pauseMenuVisible = true;
    ReleaseHeldInput();
    String^ controlsLabel = "Show touch controls";
    if (m_touchControlsVisible)
        controlsLabel = "Hide touch controls";
    PauseControlsButton->Content = controlsLabel;
    PauseMenu->Visibility = Windows::UI::Xaml::Visibility::Visible;
    UpdateGameUiVisibility();
}

void MainPage::HidePauseMenu()
{
    m_pauseMenuVisible = false;
    PauseMenu->Visibility = Windows::UI::Xaml::Visibility::Collapsed;
    m_lastTickNanos = NowNanos();
    m_nextTickNanos = m_lastTickNanos;
    UpdateGameUiVisibility();
}

void MainPage::UpdateGameUiVisibility()
{
    bool showControls = m_running && !m_pauseMenuVisible && !m_suspended && m_touchControlsVisible;
    TouchControls->Visibility = showControls ? Windows::UI::Xaml::Visibility::Visible : Windows::UI::Xaml::Visibility::Collapsed;

    SystemNavigationManager^ navigation = SystemNavigationManager::GetForCurrentView();
    if (navigation != nullptr)
    {
        navigation->AppViewBackButtonVisibility =
            (m_running && !m_pauseMenuVisible) ? AppViewBackButtonVisibility::Visible : AppViewBackButtonVisibility::Collapsed;
    }
}

void MainPage::UpdateTouchControlsLayout()
{
    if (GamePanel == nullptr || TouchControls == nullptr)
        return;

    double width = GamePanel->ActualWidth;
    double height = GamePanel->ActualHeight;
    if (width <= 0.0 || height <= 0.0)
    {
        CoreWindow^ window = CoreWindow::GetForCurrentThread();
        if (window != nullptr)
        {
            width = window->Bounds.Width;
            height = window->Bounds.Height;
        }
    }
    if (width <= 0.0 || height <= 0.0)
        return;

    double shortSide = width < height ? width : height;
    double cluster = shortSide * 0.42;
    if (cluster < 96.0) cluster = 96.0;
    double scale = cluster / 216.0;
    double sideMargin = shortSide * 0.035;
    double bottomMargin = shortSide * 0.045;

    if (DPadViewbox != nullptr)
    {
        DPadViewbox->Width = 216.0 * scale;
        DPadViewbox->Height = 216.0 * scale;
        DPadViewbox->Margin = Thickness(sideMargin, 0.0, 0.0, bottomMargin);
    }
    if (ActionViewbox != nullptr)
    {
        ActionViewbox->Width = 216.0 * scale;
        ActionViewbox->Height = 144.0 * scale;
        ActionViewbox->Margin = Thickness(0.0, 0.0, sideMargin, bottomMargin);
    }
    if (MouseViewbox != nullptr)
    {
        MouseViewbox->Width = 160.0 * scale;
        MouseViewbox->Height = 56.0 * scale;
        MouseViewbox->Margin = Thickness(0.0, 0.0, 0.0, bottomMargin);
    }
}

// ===[ XAML handlers ]===

void MainPage::OnOpenGameClicked(Object^ sender, RoutedEventArgs^ e)
{
    PickGame();
}

void MainPage::OnImportGameClicked(Object^ sender, RoutedEventArgs^ e)
{
    PickGame();
}

void MainPage::OnRefreshLibraryClicked(Object^ sender, RoutedEventArgs^ e)
{
    if (m_loading)
        return;
    CloseSidebar();
    win10mobileLogMessage("MainPage: refreshing library");
    LoadLibrary();
}

void MainPage::OnAboutCommandClicked(Object^ sender, RoutedEventArgs^ e)
{
    if (m_loading)
        return;
    ShowAbout();
}

void MainPage::OnHamburgerClicked(Object^ sender, RoutedEventArgs^ e)
{
    if (LibraryShell->IsPaneOpen)
        CloseSidebar();
    else
        OpenSidebar();
}

void MainPage::OnSidebarHomeTapped(Object^ sender, TappedRoutedEventArgs^ e)
{
    ShowLibraryHome();
    CloseSidebar();
}

void MainPage::OnSidebarImportTapped(Object^ sender, TappedRoutedEventArgs^ e)
{
    CloseSidebar();
    PickGame();
}

void MainPage::OnSidebarAboutTapped(Object^ sender, TappedRoutedEventArgs^ e)
{
    ShowAbout();
}

void MainPage::OnGameCardTapped(Object^ sender, TappedRoutedEventArgs^ e)
{
    if (m_loading)
        return;

    FrameworkElement^ card = dynamic_cast<FrameworkElement^>(sender);
    if (card == nullptr)
        return;

    // Do not launch the game when the tap came from the delete button.
    DependencyObject^ source = dynamic_cast<DependencyObject^>(e->OriginalSource);
    while (source != nullptr && source != card)
    {
        if (dynamic_cast<Button^>(source) != nullptr)
            return;
        source = VisualTreeHelper::GetParent(source);
    }

    String^ idStr = dynamic_cast<String^>(card->Tag);
    if (idStr == nullptr)
        return;

    std::wstring id(idStr->Data());
    for (auto const& game : m_library)
    {
        if (game.id == id)
        {
            e->Handled = true;
            StartLibraryGameDeferred(game.id, game.name);
            break;
        }
    }
}

void MainPage::OnGameItemClick(Object^ sender, ItemClickEventArgs^ e)
{
    if (m_loading)
        return;

    ListViewItem^ item = dynamic_cast<ListViewItem^>(e->ClickedItem);
    if (item == nullptr) return;

    String^ idStr = dynamic_cast<String^>(item->Tag);
    if (idStr == nullptr) return;

    std::wstring id(idStr->Data());
    for (auto const& game : m_library)
    {
        if (game.id == id)
        {
            StartLibraryGameDeferred(game.id, game.name);
            break;
        }
    }
}

void MainPage::OnDeleteGameClicked(Object^ sender, RoutedEventArgs^ e)
{
    Button^ button = dynamic_cast<Button^>(sender);
    if (button == nullptr) return;

    String^ idStr = dynamic_cast<String^>(button->Tag);
    if (idStr == nullptr) return;

    std::wstring id(idStr->Data());
    auto it = std::remove_if(m_library.begin(), m_library.end(),
        [&id](const LibraryGameEntry& game) { return game.id == id; });
    if (it != m_library.end())
        m_library.erase(it, m_library.end());

    SaveLibrary();
    RefreshLibraryUi();
    if (m_library.empty())
        StatusText->Text = "Tap + to import a game .zip";

    auto settings = ApplicationData::Current->LocalSettings->Values;
    if (settings != nullptr && settings->HasKey("LastPlayedId"))
    {
        String^ lastId = dynamic_cast<String^>(settings->Lookup("LastPlayedId"));
        if (lastId != nullptr && lastId == idStr)
        {
            settings->Remove("LastPlayedId");
            settings->Remove("LastPlayedName");
            try
            {
                TileUpdateManager::CreateTileUpdaterForApplication()->Clear();
            }
            catch (Exception^)
            {
            }
        }
    }

    StorageFolder^ localFolder = ApplicationData::Current->LocalFolder;
    if (localFolder == nullptr)
        return;

    create_task(localFolder->TryGetItemAsync("games")).then(
        [idStr](task<IStorageItem^> lookupTask) -> task<void>
    {
        IStorageItem^ item = nullptr;
        try { item = lookupTask.get(); } catch (...) { item = nullptr; }
        StorageFolder^ gamesFolder = dynamic_cast<StorageFolder^>(item);
        if (gamesFolder == nullptr)
            return create_task([]() {});
        return DeleteStorageFolderTask(gamesFolder, idStr);
    }).then([this, localFolder, idStr](task<void> deleteTask) -> task<void>
    {
        try { deleteTask.get(); } catch (...) {}
        return DeleteStorageFolderTask(localFolder, "saves_" + idStr);
    }).then([this](task<void> deleteTask)
    {
        try { deleteTask.get(); } catch (...) {}
        UpdateMemoryUsage();
    }, task_continuation_context::use_current());
}

void MainPage::OnPauseResumeClicked(Object^ sender, RoutedEventArgs^ e)
{
    HidePauseMenu();
}

void MainPage::OnPauseOpenClicked(Object^ sender, RoutedEventArgs^ e)
{
    HidePauseMenu();
    StopGame("");
}

void MainPage::OnPauseToggleControlsClicked(Object^ sender, RoutedEventArgs^ e)
{
    m_touchControlsVisible = !m_touchControlsVisible;
    String^ storedValue = "false";
    if (m_touchControlsVisible)
        storedValue = "true";
    ApplicationData::Current->LocalSettings->Values->Insert("TouchControlsVisible", storedValue);
    String^ controlsLabel = "Show touch controls";
    if (m_touchControlsVisible)
        controlsLabel = "Hide touch controls";
    PauseControlsButton->Content = controlsLabel;
    UpdateGameUiVisibility();
}

void MainPage::OnPauseStopClicked(Object^ sender, RoutedEventArgs^ e)
{
    StopGame("Game stopped.");
}

void MainPage::OnPauseQuitClicked(Object^ sender, RoutedEventArgs^ e)
{
    if (m_running)
    {
        win10mobileStopRunner();
        m_running = false;
    }
    Application::Current->Exit();
}

// ===[ Window / CoreWindow events ]===

void MainPage::OnWindowSizeChanged(CoreWindow^ sender, WindowSizeChangedEventArgs^ args)
{
    UpdateTouchControlsLayout();
    if (m_eglReady && m_angle != nullptr)
        m_angle->RecreateSurface();
}

void MainPage::OnWindowVisibilityChanged(CoreWindow^ sender, VisibilityChangedEventArgs^ args)
{
    if (!args->Visible)
    {
        m_suspended = true;
        ReleaseHeldInput();
        win10mobileSuspendAudio();
    }
    else
    {
        m_suspended = false;
        if (m_running)
            win10mobileResumeAudio();
        m_lastTickNanos = NowNanos();
        m_nextTickNanos = m_lastTickNanos;
    }
    UpdateGameUiVisibility();
}

void MainPage::OnBackRequested(Object^ sender, BackRequestedEventArgs^ e)
{
    if (m_loading)
    {
        e->Handled = true;
        return;
    }

    if (LibraryShell->IsPaneOpen)
    {
        CloseSidebar();
        e->Handled = true;
        return;
    }

    if (!m_running)
    {
        if (AboutContent->Visibility == Windows::UI::Xaml::Visibility::Visible)
        {
            ShowLibraryHome();
            e->Handled = true;
        }
        return;
    }

    e->Handled = true;
    if (m_pauseMenuVisible)
        HidePauseMenu();
    else
        ShowPauseMenu();
}

void MainPage::OnGamePanelSizeChanged(Object^ sender, SizeChangedEventArgs^ e)
{
    UpdateTouchControlsLayout();
    if (m_eglReady && m_angle != nullptr)
        m_angle->RecreateSurface();
}

void MainPage::OnGamePanelCompositionScaleChanged(SwapChainPanel^ sender, Object^ args)
{
    UpdateTouchControlsLayout();
    if (m_eglReady && m_angle != nullptr)
        m_angle->RecreateSurface();
}

void MainPage::OnKeyDown(CoreWindow^ sender, KeyEventArgs^ e)
{
    if (!m_running || m_pauseMenuVisible)
        return;

    int32_t key = VirtualKeyToGml(e->VirtualKey);
    if (key >= 0)
    {
        PushEvent(InputEventKind::KeyDown, key, 0, 0.0f);
        e->Handled = true;
    }
}

void MainPage::OnKeyUp(CoreWindow^ sender, KeyEventArgs^ e)
{
    if (!m_running || m_pauseMenuVisible)
        return;

    int32_t key = VirtualKeyToGml(e->VirtualKey);
    if (key >= 0)
    {
        PushEvent(InputEventKind::KeyUp, key, 0, 0.0f);
        e->Handled = true;
    }
}

void MainPage::OnCharacterReceived(CoreWindow^ sender, CharacterReceivedEventArgs^ e)
{
    if (!m_running || m_pauseMenuVisible)
        return;

    PushEvent(InputEventKind::Character, (int32_t)e->KeyCode, 0, 0.0f);
    e->Handled = true;
}

// ===[ Touch / pointer input on the game surface ]===

void MainPage::UpdateCursorFromPointer(PointerRoutedEventArgs^ e)
{
    if (e == nullptr)
        return;

    Point point = e->GetCurrentPoint(GamePanel)->Position;
    double width = GamePanel->ActualWidth;
    double height = GamePanel->ActualHeight;
    if (width <= 0.0 || height <= 0.0)
        return;

    double nx = point.X / width;
    double ny = point.Y / height;
    if (nx < 0.0) nx = 0.0;
    if (nx > 1.0) nx = 1.0;
    if (ny < 0.0) ny = 0.0;
    if (ny > 1.0) ny = 1.0;

    m_cursorX = (float)nx;
    m_cursorY = (float)ny;
}

void MainPage::OnGamePanelPointerPressed(Object^ sender, PointerRoutedEventArgs^ e)
{
    if (!m_running || m_pauseMenuVisible || m_hasGamePointer)
        return;

    Pointer^ pointer = e->Pointer;
    if (pointer == nullptr)
        return;

    m_hasGamePointer = true;
    m_activePointerId = pointer->PointerId;
    GamePanel->CapturePointer(pointer);
    UpdateCursorFromPointer(e);
    PushEvent(InputEventKind::MouseButtonDown, WIN10MOBILE_MOUSE_LEFT, 0, 0.0f);
    e->Handled = true;
}

void MainPage::OnGamePanelPointerMoved(Object^ sender, PointerRoutedEventArgs^ e)
{
    if (!m_running || m_pauseMenuVisible)
        return;

    Pointer^ pointer = e->Pointer;
    if (pointer == nullptr)
        return;

    if (m_hasGamePointer && pointer->PointerId != m_activePointerId)
        return;

    UpdateCursorFromPointer(e);
}

void MainPage::OnGamePanelPointerReleased(Object^ sender, PointerRoutedEventArgs^ e)
{
    if (!m_hasGamePointer)
        return;

    Pointer^ pointer = e->Pointer;
    if (pointer != nullptr && pointer->PointerId != m_activePointerId)
        return;

    m_hasGamePointer = false;
    m_activePointerId = 0;
    if (pointer != nullptr)
        GamePanel->ReleasePointerCapture(pointer);
    PushEvent(InputEventKind::MouseButtonUp, WIN10MOBILE_MOUSE_LEFT, 0, 0.0f);
    e->Handled = true;
}

void MainPage::OnGamePanelPointerCanceled(Object^ sender, PointerRoutedEventArgs^ e)
{
    OnGamePanelPointerReleased(sender, e);
}

void MainPage::OnGamePanelPointerCaptureLost(Object^ sender, PointerRoutedEventArgs^ e)
{
    if (!m_hasGamePointer)
        return;

    m_hasGamePointer = false;
    m_activePointerId = 0;
    PushEvent(InputEventKind::MouseButtonUp, WIN10MOBILE_MOUSE_LEFT, 0, 0.0f);
}

// ===[ Virtual touch buttons ]===

void MainPage::HandleAction(const std::wstring& action, bool down)
{
    if (!m_running)
        return;

    InputEventKind keyKind = down ? InputEventKind::KeyDown : InputEventKind::KeyUp;
    InputEventKind mouseKind = down ? InputEventKind::MouseButtonDown : InputEventKind::MouseButtonUp;

    if (action == L"up") {
        PushEvent(keyKind, 38, 0, 0.0f);
    } else if (action == L"down") {
        PushEvent(keyKind, 40, 0, 0.0f);
    } else if (action == L"left") {
        PushEvent(keyKind, 37, 0, 0.0f);
    } else if (action == L"right") {
        PushEvent(keyKind, 39, 0, 0.0f);
    } else if (action == L"confirm") {
        PushEvent(keyKind, 90, 0, 0.0f); // Z
    } else if (action == L"cancel") {
        PushEvent(keyKind, 88, 0, 0.0f); // X
    } else if (action == L"start") {
        PushEvent(keyKind, 13, 0, 0.0f); // Enter
    } else if (action == L"select") {
        PushEvent(keyKind, 9, 0, 0.0f); // Tab
    } else if (action == L"menu") {
        PushEvent(keyKind, 27, 0, 0.0f); // Escape
    } else if (action == L"run") {
        PushEvent(keyKind, 16, 0, 0.0f); // Shift
    } else if (action == L"mouseleft") {
        PushEvent(mouseKind, WIN10MOBILE_MOUSE_LEFT, 0, 0.0f);
    } else if (action == L"mouseright") {
        PushEvent(mouseKind, WIN10MOBILE_MOUSE_RIGHT, 0, 0.0f);
    }
}

void MainPage::OnVirtualButtonPressed(Object^ sender, PointerRoutedEventArgs^ e)
{
    if (!m_running || m_pauseMenuVisible)
        return;

    FrameworkElement^ element = dynamic_cast<FrameworkElement^>(sender);
    if (element == nullptr)
        return;

    String^ tag = dynamic_cast<String^>(element->Tag);
    if (tag == nullptr)
        return;

    Pointer^ pointer = e->Pointer;
    if (pointer == nullptr)
        return;

    uint32_t pointerId = pointer->PointerId;
    if (m_buttonPointers.find(pointerId) != m_buttonPointers.end())
        return;

    std::wstring action(tag->Data());
    for (auto const& existing : m_buttonPointers)
    {
        if (existing.second == action)
            return;
    }

    m_buttonPointers[pointerId] = action;
    element->CapturePointer(pointer);
    HandleAction(action, true);
    e->Handled = true;
}

void MainPage::OnVirtualButtonReleased(Object^ sender, PointerRoutedEventArgs^ e)
{
    Pointer^ pointer = e->Pointer;
    if (pointer == nullptr)
        return;

    uint32_t pointerId = pointer->PointerId;
    auto found = m_buttonPointers.find(pointerId);
    if (found == m_buttonPointers.end())
        return;

    std::wstring action = found->second;
    m_buttonPointers.erase(found);

    FrameworkElement^ element = dynamic_cast<FrameworkElement^>(sender);
    if (element != nullptr)
        element->ReleasePointerCapture(pointer);

    HandleAction(action, false);
    e->Handled = true;
}

// ===[ Gamepad input (Windows.Gaming.Input) ]===

void MainPage::ResetGamepadState()
{
    for (size_t i = 0; i < m_gamepads.size(); i++)
    {
        m_gamepads[i] = nullptr;
        m_gamepadConnected[i] = false;
        m_gamepadButtons[i] = 0;
        m_gamepadAxes[i].fill(0.0f);
        m_gamepadTriggerDown[i].fill(false);
        m_gamepadTriggerValue[i].fill(0.0f);
    }
}

void MainPage::PollGamepads()
{
    if (!m_running)
        return;

    auto pads = Gamepad::Gamepads;
    unsigned int padCount = pads != nullptr ? pads->Size : 0;

    // Drop pads that have been removed from the system.
    for (size_t slot = 0; slot < m_gamepads.size(); slot++)
    {
        if (m_gamepads[slot] == nullptr)
            continue;

        bool stillPresent = false;
        for (unsigned int i = 0; i < padCount; i++)
        {
            if (pads->GetAt(i) == m_gamepads[slot])
            {
                stillPresent = true;
                break;
            }
        }

        if (!stillPresent)
        {
            m_gamepads[slot] = nullptr;
            if (m_gamepadConnected[slot])
            {
                PushEvent(InputEventKind::GamepadDisconnected, (int32_t)slot, 0, 0.0f);
                m_gamepadConnected[slot] = false;
            }
            m_gamepadButtons[slot] = 0;
            m_gamepadAxes[slot].fill(0.0f);
            m_gamepadTriggerDown[slot].fill(false);
            m_gamepadTriggerValue[slot].fill(0.0f);
        }
    }

    // Assign newly attached pads to the lowest free slot.
    for (unsigned int padIndex = 0; padIndex < padCount; padIndex++)
    {
        Gamepad^ pad = pads->GetAt(padIndex);
        if (pad == nullptr)
            continue;

        bool known = false;
        for (size_t slot = 0; slot < m_gamepads.size(); slot++)
        {
            if (m_gamepads[slot] != nullptr && m_gamepads[slot] == pad)
            {
                known = true;
                break;
            }
        }
        if (known)
            continue;

        for (size_t slot = 0; slot < m_gamepads.size(); slot++)
        {
            if (m_gamepads[slot] == nullptr)
            {
                m_gamepads[slot] = pad;
                m_gamepadConnected[slot] = false;
                m_gamepadButtons[slot] = 0;
                m_gamepadAxes[slot].fill(0.0f);
                m_gamepadTriggerDown[slot].fill(false);
                m_gamepadTriggerValue[slot].fill(0.0f);
                break;
            }
        }
    }

    static const GamepadButtons buttonMasks[] =
    {
        GamepadButtons::A,
        GamepadButtons::B,
        GamepadButtons::X,
        GamepadButtons::Y,
        GamepadButtons::LeftShoulder,
        GamepadButtons::RightShoulder,
        GamepadButtons::View,
        GamepadButtons::Menu,
        GamepadButtons::LeftThumbstick,
        GamepadButtons::RightThumbstick,
        GamepadButtons::DPadUp,
        GamepadButtons::DPadDown,
        GamepadButtons::DPadLeft,
        GamepadButtons::DPadRight,
    };
    static const int32_t buttonIndices[] =
    {
        0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 15
    };
    const size_t buttonCount = sizeof(buttonMasks) / sizeof(buttonMasks[0]);

    for (size_t slot = 0; slot < m_gamepads.size(); slot++)
    {
        Gamepad^ pad = m_gamepads[slot];
        if (pad == nullptr)
            continue;

        if (!m_gamepadConnected[slot])
        {
            m_gamepadConnected[slot] = true;
            PushEvent(InputEventKind::GamepadConnected, (int32_t)slot, 0, 0.0f);
        }

        GamepadReading reading = pad->GetCurrentReading();
        uint32_t buttons = static_cast<uint32_t>(reading.Buttons);
        uint32_t previousButtons = m_gamepadButtons[slot];

        for (size_t i = 0; i < buttonCount; i++)
        {
            uint32_t mask = static_cast<uint32_t>(buttonMasks[i]);
            bool isDown = (buttons & mask) != 0;
            bool wasDown = (previousButtons & mask) != 0;
            if (isDown != wasDown)
                PushEvent(InputEventKind::GamepadButton, (int32_t)slot, buttonIndices[i], isDown ? 1.0f : 0.0f);
        }
        m_gamepadButtons[slot] = buttons;

        // Triggers map to canonical buttons 6 (LT) and 7 (RT).
        float triggers[2] = { (float)reading.LeftTrigger, (float)reading.RightTrigger };
        for (int t = 0; t < 2; t++)
        {
            bool isDown = triggers[t] >= 0.5f;
            if (isDown != m_gamepadTriggerDown[slot][t])
            {
                m_gamepadTriggerDown[slot][t] = isDown;
                PushEvent(InputEventKind::GamepadButton, (int32_t)slot, t == 0 ? 6 : 7, isDown ? 1.0f : 0.0f);
            }
            if (std::fabs(triggers[t] - m_gamepadTriggerValue[slot][t]) > 0.001f)
            {
                m_gamepadTriggerValue[slot][t] = triggers[t];
                PushEvent(InputEventKind::GamepadButtonValue, (int32_t)slot, t == 0 ? 6 : 7, triggers[t]);
            }
        }

        // Windows.Gaming.Input uses up = +Y while GML/SDL use up = -Y.
        float axes[4] =
        {
            (float)reading.LeftThumbstickX,
            -(float)reading.LeftThumbstickY,
            (float)reading.RightThumbstickX,
            -(float)reading.RightThumbstickY,
        };
        for (int axis = 0; axis < 4; axis++)
        {
            if (std::fabs(axes[axis] - m_gamepadAxes[slot][axis]) > 0.001f)
            {
                m_gamepadAxes[slot][axis] = axes[axis];
                PushEvent(InputEventKind::GamepadAxis, (int32_t)slot, axis, axes[axis]);
            }
        }
    }
}

// ===[ Input queue and rendering ]===

void MainPage::PushEvent(InputEventKind kind, int32_t a, int32_t b, float value)
{
    InputEvent ev;
    ev.kind = kind;
    ev.a = a;
    ev.b = b;
    ev.value = value;
    m_inputQueue.push_back(ev);
}

void MainPage::ReleaseHeldInput()
{
    if (!m_buttonPointers.empty())
    {
        std::map<uint32_t, std::wstring> held;
        held.swap(m_buttonPointers);
        for (auto const& entry : held)
        {
            HandleAction(entry.second, false);
        }
    }

    if (m_hasGamePointer)
    {
        m_hasGamePointer = false;
        m_activePointerId = 0;
        PushEvent(InputEventKind::MouseButtonUp, WIN10MOBILE_MOUSE_LEFT, 0, 0.0f);
    }
}

void MainPage::ProcessInputQueue()
{
    std::vector<InputEvent> queue;
    queue.swap(m_inputQueue);

    for (auto const& ev : queue)
    {
        switch (ev.kind)
        {
            case InputEventKind::KeyDown:
                win10mobileOnKeyDown(ev.a);
                break;
            case InputEventKind::KeyUp:
                win10mobileOnKeyUp(ev.a);
                break;
            case InputEventKind::Character:
                win10mobileOnCharacter(ev.a);
                break;
            case InputEventKind::MouseButtonDown:
                win10mobileSetMouseButtonState(ev.a, true);
                break;
            case InputEventKind::MouseButtonUp:
                win10mobileSetMouseButtonState(ev.a, false);
                break;
            case InputEventKind::GamepadConnected:
                win10mobileGamepadConnected(ev.a, "Windows.Gaming.Input Gamepad");
                break;
            case InputEventKind::GamepadDisconnected:
                win10mobileGamepadDisconnected(ev.a);
                break;
            case InputEventKind::GamepadButton:
                win10mobileGamepadButton(ev.a, ev.b, ev.value != 0.0f);
                break;
            case InputEventKind::GamepadButtonValue:
                win10mobileGamepadButtonValue(ev.a, ev.b, ev.value);
                break;
            case InputEventKind::GamepadAxis:
                win10mobileGamepadAxis(ev.a, ev.b, ev.value);
                break;
            default:
                break;
        }
    }
}

void MainPage::OnRendering(Object^ sender, Object^ e)
{
    if (!m_running || !m_eglReady || m_angle == nullptr || m_suspended || m_pauseMenuVisible)
        return;

    PollGamepads();

    uint64_t now = NowNanos();
    int32_t targetHz = win10mobileGetTargetFrameHz();
    if (targetHz <= 0)
        targetHz = 60;

    uint64_t interval = 1000000000ULL / (uint64_t)targetHz;
    if (m_nextTickNanos == 0)
    {
        m_lastTickNanos = now;
        m_nextTickNanos = now;
    }
    if (now < m_nextTickNanos)
        return;

    float deltaSeconds = (float)((double)(now - m_lastTickNanos) / 1000000000.0);
    if (deltaSeconds < 0.0f) deltaSeconds = 0.0f;
    if (deltaSeconds > 0.25f) deltaSeconds = 0.25f;
    m_lastTickNanos = now;
    m_nextTickNanos = now + interval;

    int32_t surfaceW = 0;
    int32_t surfaceH = 0;
    m_angle->QuerySize(&surfaceW, &surfaceH);
    if (surfaceW <= 0 || surfaceH <= 0)
        return;

    if (!m_angle->MakeCurrent())
        return;

    win10mobileBeginFrame();
    win10mobileSetNormalizedCursorPosition(m_cursorX, m_cursorY);
    ProcessInputQueue();

    int32_t result = win10mobileStepAndDraw(surfaceW, surfaceH, deltaSeconds);
    if (result == WIN10MOBILE_STEP_SHOULD_EXIT)
    {
        StopGame("The game has exited.");
        return;
    }

    if (result != WIN10MOBILE_STEP_CONTINUE_NO_SWAP)
    {
        m_angle->SwapBuffers();
    }
}
