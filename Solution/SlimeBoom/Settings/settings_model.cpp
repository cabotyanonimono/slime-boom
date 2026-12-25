#include "pch.h"
#include "settings_model.h"


#include "application.h"
#include "Asset/persistent_data_store.h"
#include "Audio/audio.h"

namespace
{
constexpr auto kSettingsPath = "user_settings.json";
constexpr auto kVolumeKey = "volume";
constexpr auto kFullscreenKey = "fullscreen";
constexpr auto kScreenWidthKey = "screen_width";
constexpr auto kScreenHeightKey = "screen_height";
constexpr DWORD kWindowedStyle = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

MONITORINFO CurrentMonitorInfo()
{
    MONITORINFO info = {};
    info.cbSize = sizeof(info);
    GetMonitorInfo(MonitorFromWindow(engine::Application::WindowHandle(), MONITOR_DEFAULTTONEAREST), &info);
    return info;
}

/// 描画する範囲が指定した大きさになるときの、枠を含めたウィンドウの大きさを返す。
SIZE WindowedOuterSize(const int width, const int height)
{
    RECT rect = {0, 0, width, height};
    AdjustWindowRect(&rect, kWindowedStyle, false);
    return {rect.right - rect.left, rect.bottom - rect.top};
}

/// 整数を読み込む。キーが無い、またはintで表せない値(小数や大きすぎる数)のときは、default_valueを返す。
int ReadInt(const rapidjson::Document& document, const char* key, const int default_value)
{
    // PersistentDataStore::GetIntは、小数だと例外を投げるので使わない
    const auto it = document.FindMember(key);
    return it != document.MemberEnd() && it->value.IsInt() ? it->value.GetInt() : default_value;
}
}

namespace SlimeBoom
{
SettingsModel SettingsModel::Load()
{
    SettingsModel model;
    std::ifstream ifs(kSettingsPath);
    if (!ifs)
        return model;

    std::stringstream ss;
    ss << ifs.rdbuf();
    rapidjson::Document document;
    document.Parse(ss.str().c_str());
    if (document.HasParseError() || !document.IsObject())
        return model;

    const engine::PersistentDataStore store(&document, &document);
    model.volume = std::clamp(ReadInt(document, kVolumeKey, model.volume), 0, kMaxVolume);

    const ScreenSize saved_size = {
        ReadInt(document, kScreenWidthKey, 0), ReadInt(document, kScreenHeightKey, 0), store.GetBool(kFullscreenKey, true)
    };
    // モニターが変わって選べなくなったサイズは、既定の全画面に戻す
    const auto sizes = AvailableScreenSizes();
    if (std::ranges::find(sizes, saved_size) != sizes.end())
        model.screen_size = saved_size;
    return model;
}

void SettingsModel::ApplySaved()
{
    const auto model = Load();
    model.ApplyVolume();
    model.ApplyScreenSize();
}

std::vector<ScreenSize> SettingsModel::AvailableScreenSizes()
{
    constexpr std::array windowed_sizes = {
        ScreenSize{960, 540, false}, ScreenSize{1280, 720, false}, ScreenSize{1600, 900, false},
        ScreenSize{1920, 1080, false}, ScreenSize{2560, 1440, false}
    };

    const RECT work = CurrentMonitorInfo().rcWork;
    std::vector<ScreenSize> sizes;
    for (const auto& size : windowed_sizes)
    {
        const auto outer = WindowedOuterSize(size.width, size.height);
        if (outer.cx <= work.right - work.left && outer.cy <= work.bottom - work.top)
            sizes.push_back(size);
    }
    sizes.push_back(ScreenSize{});
    return sizes;
}

void SettingsModel::Save() const
{
    rapidjson::Document document(rapidjson::kObjectType);
    const engine::PersistentDataStore store(&document, &document);
    store.SetInt(kVolumeKey, volume);
    store.SetBool(kFullscreenKey, screen_size.is_fullscreen);
    store.SetInt(kScreenWidthKey, screen_size.width);
    store.SetInt(kScreenHeightKey, screen_size.height);

    rapidjson::StringBuffer buffer;
    rapidjson::PrettyWriter writer(buffer);
    document.Accept(writer);
    std::ofstream(kSettingsPath) << buffer.GetString();
}

void SettingsModel::ApplyVolume() const
{
    engine::Audio::Instance()->SetMasterVolume(static_cast<float>(volume) / static_cast<float>(kMaxVolume));
}

void SettingsModel::ApplyScreenSize() const
{
    const HWND window = engine::Application::WindowHandle();
    const auto monitor = CurrentMonitorInfo();
    constexpr UINT flags = SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE;

    if (screen_size.is_fullscreen)
    {
        const RECT& area = monitor.rcMonitor;
        SetWindowLongPtr(window, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(window, nullptr, area.left, area.top, area.right - area.left, area.bottom - area.top, flags);
        return;
    }

    const RECT& work = monitor.rcWork;
    const auto outer = WindowedOuterSize(screen_size.width, screen_size.height);
    engine::Application::SetWindowTitle("Slime Boom");
    SetWindowLongPtr(window, GWL_STYLE, kWindowedStyle | WS_VISIBLE);
    SetWindowPos(window, nullptr, (work.left + work.right - outer.cx) / 2, (work.top + work.bottom - outer.cy) / 2,
                 outer.cx, outer.cy, flags);
}
}
