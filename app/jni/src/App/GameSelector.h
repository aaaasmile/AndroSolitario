#ifndef __GAMESELECTOR__H_
#define __GAMESELECTOR__H_

#include "GameSettings.h"
#include "Languages.h"
#include "Traits.h"

using namespace traits;

class GameSelector {
   public:
    GameSelector();
    ~GameSelector();
    GameGfxCb PrepGameGfx();
    OptionsGfxCb PrepOptionsGfx();
    HighScoreGfxCb PrepHighScoreGfx();
    CreditsGfxCb PrepCreditsGfx();
    GameHelpPagesCb PrepareGameHelpPages();
    enum Languages::eStringID GetGameTitle();
    const char* GetTitleImageFile() const;
    const char* GetSceneBackgroundFile(SceneBackgroundContext context) const;
    void InitializeGameSettings();
    void ApplyLoadedSettings();

   private:
    void* _p_Gfx;
    void* _p_OptionsGfx;
    void* _p_HighScoreGfx;
    void* _p_CreditsGfx;
};

#endif