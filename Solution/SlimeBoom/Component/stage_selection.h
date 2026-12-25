#pragma once

namespace SlimeBoom
{
// 難易度(ステージ)。1が簡単、2が普通、3が難しい。
enum class kStage
{
    kStage1 = 1,
    kStage2 = 2,
    kStage3 = 3
};

// タイトル画面で選ばれたステージを、シーンをまたいで保持する。
class StageSelection
{
    inline static kStage m_stage_ = kStage::kStage2;

public:
    /// 選択したステージを設定する。
    static void SetStage(kStage stage) { m_stage_ = stage; }
    /// 選択されているステージを返す。
    static kStage GetStage() { return m_stage_; }
    /// 選択されているステージのゲームシーンのパスを返す。
    static const char* GetScenePath()
    {
        switch (m_stage_)
        {
        case kStage::kStage1: return "Resources/Scenes/Game/game_easy.scene";
        case kStage::kStage3: return "Resources/Scenes/Game/game_hard.scene";
        default: return "Resources/Scenes/Game/game.scene";
        }
    }
};
}
