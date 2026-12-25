#pragma once

namespace SlimeBoom
{
// 画面サイズの選択肢。全画面のときは、widthとheightを使わない。
struct ScreenSize
{
    int width = 0;
    int height = 0;
    bool is_fullscreen = true;

    bool operator==(const ScreenSize&) const = default;
};

// 設定項目(音量・画面サイズ)を保持し、ファイルへの保存とゲームへの適用を行うデータ。
struct SettingsModel
{
    static constexpr int kMaxVolume = 100;

    // 全体の音量(0～100%)
    int volume = kMaxVolume;
    ScreenSize screen_size;

    /// 保存された設定を読み込む。ファイルが無い、または壊れている項目は既定値になる。
    static SettingsModel Load();
    /// 保存された設定を読み込んで適用する。ファイルが無いときは、既定値を適用する。起動時に1度だけ呼ぶ。
    static void ApplySaved();
    /// 今のモニターで選べる画面サイズを、小さい順に返す。最後は必ず全画面になる。
    static std::vector<ScreenSize> AvailableScreenSizes();

    /// 設定をファイルに保存する。
    void Save() const;
    /// 音量をゲーム全体に反映する。
    void ApplyVolume() const;
    /// 画面サイズをウィンドウに反映する。全画面は枠なし、それ以外はタイトルバー付きでモニターの中央に置く。
    void ApplyScreenSize() const;
};
}
