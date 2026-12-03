#ifndef __GAMESELECTOR__H_
#define __GAMESELECTOR__H_

#include "GameSettings.h"
#include "Languages.h"
#include "Traits.h"

using namespace traits;

class GameSelector {
   public:
    virtual ~GameSelector() = default;
    virtual GameGfxCb PrepGameGfx() = 0;
    virtual OptionsGfxCb PrepOptionsGfx() = 0;
    virtual HighScoreGfxCb PrepHighScoreGfx() = 0;
    virtual CreditsGfxCb PrepCreditsGfx() = 0;
    virtual MusicManagerCb PrepareMusicManager() = 0;
    virtual GameHelpPagesCb PrepareGameHelpPages() = 0;
    virtual enum Languages::eStringID GetGameTitle() = 0;
    virtual const char* GetTitleImageFile() const = 0;
    virtual const char* GetSceneBackgroundFile(
        SceneBackgroundContext context) const = 0;
    virtual void InitializeGameSettings() = 0;
    virtual void ApplyLoadedSettings() = 0;
};

GameSelector* CreateGameSelector();

#endif
