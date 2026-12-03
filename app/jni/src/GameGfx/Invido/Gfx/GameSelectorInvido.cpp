#include "GameSelector.h"

class GameSelectorInvido final : public GameSelector {
   public:
    GameSelectorInvido();
    ~GameSelectorInvido() override;
    GameGfxCb PrepGameGfx() override;
    OptionsGfxCb PrepOptionsGfx() override;
    HighScoreGfxCb PrepHighScoreGfx() override;
    CreditsGfxCb PrepCreditsGfx() override;
    MusicManagerCb PrepareMusicManager() override;
    GameHelpPagesCb PrepareGameHelpPages() override;
    enum Languages::eStringID GetGameTitle() override;
    const char* GetTitleImageFile() const override;
    const char* GetSceneBackgroundFile(
        SceneBackgroundContext context) const override;
    void InitializeGameSettings() override;
    void ApplyLoadedSettings() override;

   private:
    void* _p_Gfx;
    void* _p_OptionsGfx;
    void* _p_HighScoreGfx;
    void* _p_CreditsGfx;
};

#include "Config.h"
#include "CreditsInvidoView.h"
#include "GameSettings.h"
#include "HighScoreInvidoGfx.h"
#include "InvidoGfx.h"
#include "MusicManager.h"
#include "OptionsInvidoGfx.h"

GameSelectorInvido::GameSelectorInvido() {
    _p_Gfx = NULL;
    _p_OptionsGfx = NULL;
    _p_HighScoreGfx = NULL;
    _p_CreditsGfx = NULL;
    GameSettings* pGameSettings = GameSettings::GetSettings();
    pGameSettings->SetGameTypeGfx(GameTypeEnum::Invido, "Invido");
}

GameSelectorInvido::~GameSelectorInvido() {
    delete (invido::InvidoGfx*)_p_Gfx;
    delete (OptionsInvidoGfx*)_p_OptionsGfx;
    delete (HighScoreInvidoGfx*)_p_HighScoreGfx;
    delete (CreditsInvidoView*)_p_CreditsGfx;
}

LPErrInApp fncBind_HandleEvent(void* self, SDL_Event* pEvent,
                               const SDL_Point& targetPos) {
    invido::InvidoGfx* pInvidoGfx = (invido::InvidoGfx*)self;
    return pInvidoGfx->HandleEvent(pEvent, targetPos);
}

LPErrInApp fncBind_HandleIterate(void* self, bool& done) {
    invido::InvidoGfx* pInvidoGfx = (invido::InvidoGfx*)self;
    return pInvidoGfx->HandleIterate(done);
}

LPErrInApp fncBind_Initialize(void* self, SDL_Surface* pScreen,
                              UpdateScreenCb& fnUpdateScreen,
                              SDL_Window* pWindow,
                              SDL_Surface* pSceneBackground) {
    invido::InvidoGfx* pInvidoGfx = (invido::InvidoGfx*)self;
    return pInvidoGfx->Initialize(pScreen, fnUpdateScreen, pWindow,
                                  pSceneBackground);
}

void fncBind_GetHelpPagesInvidoENG(void* self, std::vector<HelpPage>& pages) {
    TRACE_DEBUG("[fncBind_GetHelpPages] build pages for Invido ENG\n");
    pages.clear();
}

void fncBind_GetHelpPagesInvidoITA(void* self, std::vector<HelpPage>& pages) {
    TRACE_DEBUG("[fncBind_GetHelpPages] build pages for Invido ITA\n");
    pages.clear();
}

LPErrInApp fncBind_Show(void* self) {
    invido::InvidoGfx* pInvidoGfx = (invido::InvidoGfx*)self;
    return pInvidoGfx->Show();
}

LPErrInApp fncBind_OnResize(void* self, SDL_Surface* pScreen) {
    invido::InvidoGfx* pInvidoGfx = (invido::InvidoGfx*)self;
    return pInvidoGfx->OnResize(pScreen);
}

static void fncBind_SetSceneBackground(void* self,
                                       SDL_Surface* pSceneBackground) {
    invido::InvidoGfx* pInvidoGfx = (invido::InvidoGfx*)self;
    pInvidoGfx->SetSceneBackground(pSceneBackground);
}

static LPErrInApp optionsInvidoHandleEvent(void* self, SDL_Event* pEvent,
                                           const SDL_Point& targetPos) {
    return ((OptionsInvidoGfx*)self)->HandleEvent(pEvent, targetPos);
}

static LPErrInApp optionsInvidoHandleIterate(void* self, bool& done) {
    return ((OptionsInvidoGfx*)self)->HandleIterate(done);
}

static bool optionsInvidoIsOngoing(void* self) {
    return ((OptionsInvidoGfx*)self)->IsOngoing();
}

static LPErrInApp optionsInvidoInitialize(void* self, SDL_Surface* pScreen,
                                          UpdateScreenCb& fnUpdateScreen,
                                          OptionDelegator& optDlg,
                                          SDL_Window* pWindow) {
    return ((OptionsInvidoGfx*)self)
        ->Initialize(pScreen, fnUpdateScreen, optDlg, pWindow);
}

static LPErrInApp optionsInvidoShow(void* self, SDL_Surface* pSceneBackground,
                                    std::string& caption) {
    return ((OptionsInvidoGfx*)self)->Show(pSceneBackground, caption);
}

static void optionsInvidoReset(void* self) {
    ((OptionsInvidoGfx*)self)->Reset();
}

static LPErrInApp optionsInvidoUpdateScreen(void* self, SDL_Surface* pScreen,
                                            SDL_Surface* pSceneBackground) {
    return ((OptionsInvidoGfx*)self)->UpdateScreen(pScreen, pSceneBackground);
}

OptionsGfxCb GameSelectorInvido::PrepOptionsGfx() {
    delete (OptionsInvidoGfx*)_p_OptionsGfx;
    _p_OptionsGfx = new OptionsInvidoGfx();

    static VOptionsGfxCb const tc = {
        .HandleEvent = (&optionsInvidoHandleEvent),
        .HandleIterate = (&optionsInvidoHandleIterate),
        .IsOngoing = (&optionsInvidoIsOngoing),
        .Initialize = (&optionsInvidoInitialize),
        .Show = (&optionsInvidoShow),
        .Reset = (&optionsInvidoReset),
        .UpdateScreen = (&optionsInvidoUpdateScreen)};
    return (OptionsGfxCb){.tc = &tc, .self = _p_OptionsGfx};
}

static LPErrInApp highScoreInvidoLoad(void* self) {
    return ((HighScoreInvidoGfx*)self)->Load();
}

static LPErrInApp highScoreInvidoHandleEvent(void* self, SDL_Event* pEvent) {
    return ((HighScoreInvidoGfx*)self)->HandleEvent(pEvent);
}

static LPErrInApp highScoreInvidoHandleIterate(void* self, bool& done) {
    return ((HighScoreInvidoGfx*)self)->HandleIterate(done);
}

static bool highScoreInvidoIsOngoing(void* self) {
    return ((HighScoreInvidoGfx*)self)->IsOngoing();
}

static void highScoreInvidoReset(void* self) {
    ((HighScoreInvidoGfx*)self)->Reset();
}

static LPErrInApp highScoreInvidoShow(void* self, SDL_Surface* pScreen,
                                      SDL_Surface* pSurfTitle,
                                      UpdateScreenCb& fnUpdateScreen) {
    return ((HighScoreInvidoGfx*)self)
        ->Show(pScreen, pSurfTitle, fnUpdateScreen);
}

static void highScoreInvidoUpdateScreen(void* self, SDL_Surface* pScreen) {
    ((HighScoreInvidoGfx*)self)->UpdateScreen(pScreen);
}

static LPErrInApp creditsInvidoHandleEvent(void* self, SDL_Event* pEvent) {
    return ((CreditsInvidoView*)self)->HandleEvent(pEvent);
}

static LPErrInApp creditsInvidoHandleIterate(void* self, bool& done) {
    return ((CreditsInvidoView*)self)->HandleIterate(done);
}

static bool creditsInvidoIsOngoing(void* self) {
    return ((CreditsInvidoView*)self)->IsOngoing();
}

static void creditsInvidoReset(void* self) {
    ((CreditsInvidoView*)self)->Reset();
}

static void creditsInvidoShow(void* self, SDL_Surface* pScreen,
                              SDL_Surface* pSurfTitle,
                              UpdateScreenCb& fnUpdateScreen) {
    ((CreditsInvidoView*)self)->Show(pScreen, pSurfTitle, fnUpdateScreen);
}

static void creditsInvidoUpdateScreen(void* self, SDL_Surface* pScreen) {
    ((CreditsInvidoView*)self)->UpdateScreen(pScreen);
}

CreditsGfxCb GameSelectorInvido::PrepCreditsGfx() {
    if (_p_CreditsGfx == NULL) {
        _p_CreditsGfx = new CreditsInvidoView();
    }
    static VCreditsGfxCb const tc = {
        .HandleEvent = (&creditsInvidoHandleEvent),
        .HandleIterate = (&creditsInvidoHandleIterate),
        .IsOngoing = (&creditsInvidoIsOngoing),
        .Reset = (&creditsInvidoReset),
        .Show = (&creditsInvidoShow),
        .UpdateScreen = (&creditsInvidoUpdateScreen)};
    return (CreditsGfxCb){.tc = &tc, .self = _p_CreditsGfx};
}

HighScoreGfxCb GameSelectorInvido::PrepHighScoreGfx() {
    if (_p_HighScoreGfx == NULL) {
        _p_HighScoreGfx = new HighScoreInvidoGfx();
    }
    static VHighScoreGfxCb const tc = {
        .Load = (&highScoreInvidoLoad),
        .HandleEvent = (&highScoreInvidoHandleEvent),
        .HandleIterate = (&highScoreInvidoHandleIterate),
        .IsOngoing = (&highScoreInvidoIsOngoing),
        .Reset = (&highScoreInvidoReset),
        .Show = (&highScoreInvidoShow),
        .UpdateScreen = (&highScoreInvidoUpdateScreen)};
    return (HighScoreGfxCb){.tc = &tc, .self = _p_HighScoreGfx};
}

GameGfxCb GameSelectorInvido::PrepGameGfx() {
    if (_p_Gfx != NULL) {
        delete (invido::InvidoGfx*)_p_Gfx;
    }
    _p_Gfx = new invido::InvidoGfx();
    ((invido::InvidoGfx*)_p_Gfx)
        ->SetHighScore((HighScoreInvidoGfx*)_p_HighScoreGfx);
    static VGameGfxCb const tc = {
        .HandleEvent = (&fncBind_HandleEvent),
        .HandleIterate = (&fncBind_HandleIterate),
        .Initialize = (&fncBind_Initialize),
        .SetSceneBackground = (&fncBind_SetSceneBackground),
        .Show = (&fncBind_Show),
        .OnResize = (&fncBind_OnResize)};
    return (GameGfxCb){.tc = &tc, .self = _p_Gfx};
}

GameHelpPagesCb GameSelectorInvido::PrepareGameHelpPages() {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    if (pGameSettings->CurrentLanguage == Languages::eLangId::LANG_ENG) {
        static VGameHelpPagesCb const tc = {
            .GetHelpPages = (&fncBind_GetHelpPagesInvidoENG)};
        return (GameHelpPagesCb){.tc = &tc, .self = this};
    } else {
        static VGameHelpPagesCb const tc = {
            .GetHelpPages = (&fncBind_GetHelpPagesInvidoITA)};
        return (GameHelpPagesCb){.tc = &tc, .self = this};
    }
}

static void registerInvidoMusicFiles(void*, MusicManager* pMusicManager) {
    // Oggs
    pMusicManager->AddSoundFileName(MusicManager::MUSIC_INIT_SND,
                                    DATA_PREFIX "music/wolmer-invido.ogg");
    pMusicManager->AddSoundFileName(MusicManager::MUSIC_CREDITS_SND,
                                    DATA_PREFIX "music/watermusic.ogg");
    // Wav
    pMusicManager->AddWavFileName(MusicManager::EFFECT_OVER,
                                  DATA_PREFIX "music/click_over.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_EFC_CLICK, DATA_PREFIX
                                  "invido/music/effects/click_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_MONTE, DATA_PREFIX
                                  "invido/music/voci/synth_female/amonte.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_INVIDO, DATA_PREFIX
                                  "invido/music/voci/synth_female/invido.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_TRASMAS, DATA_PREFIX
                                  "invido/music/voci/synth_female/trasmas.wav");
    pMusicManager->AddWavFileName(
        MusicManager::SND_WAV_SYF_NOEF,
        DATA_PREFIX "invido/music/voci/synth_female/trasmasnof.wav");
    pMusicManager->AddWavFileName(
        MusicManager::SND_WAV_SYF_FUORIGI,
        DATA_PREFIX "invido/music/voci/synth_female/fuorigioco.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_PARTIDA, DATA_PREFIX
                                  "invido/music/voci/synth_female/partida.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_VABENE, DATA_PREFIX
                                  "invido/music/voci/synth_female/vabene.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_VUVIA, DATA_PREFIX
                                  "invido/music/voci/synth_female/avuvia.wav");
    pMusicManager->AddWavFileName(
        MusicManager::SND_WAV_SYF_CHIADIPIU,
        DATA_PREFIX "invido/music/voci/synth_female/chiamadipiu.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_NO, DATA_PREFIX
                                  "invido/music/voci/synth_female/no.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_WAV_SYF_GIOCA, DATA_PREFIX
                                  "invido/music/voci/synth_female/gioca.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_MONTE_NORM, DATA_PREFIX
                                  "invido/music/voci/ig/monte_n_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_INV_NORM, DATA_PREFIX
                                  "invido/music/voci/ig/invido_secco_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_TRASMAS, DATA_PREFIX
                                  "invido/music/voci/ig/trasmas_n_4bit.wav");
    pMusicManager->AddWavFileName(
        MusicManager::SND_IG_TRASNOEF,
        DATA_PREFIX "invido/music/voci/ig/trasmasnoef_n_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_FUORIGIOCO, DATA_PREFIX
                                  "invido/music/voci/ig/foerajeuq_n_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_PARTIDA, DATA_PREFIX
                                  "invido/music/voci/ig/partida_n_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_VABENE, DATA_PREFIX
                                  "invido/music/voci/ig/vabene_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_VUVIA, DATA_PREFIX
                                  "invido/music/voci/ig/vuvia_n_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_CHIAMAPIU, DATA_PREFIX
                                  "invido/music/voci/ig/chiamadipiu_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_NO, DATA_PREFIX
                                  "invido/music/voci/ig/no_n_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_GIOCA, DATA_PREFIX
                                  "invido/music/voci/ig/gioca_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_IG_BORTOLO, DATA_PREFIX
                                  "invido/music/voci/ig/no_bortolo_4bit.wav");
}

MusicManagerCb GameSelectorInvido::PrepareMusicManager() {
    static VMusicManagerCb const tc = {.RegisterFiles =
                                           (&registerInvidoMusicFiles)};
    return (MusicManagerCb){.tc = &tc, .self = this};
}

enum Languages::eStringID GameSelectorInvido::GetGameTitle() {
    return Languages::ID_INVIDO;
}

const char* GameSelectorInvido::GetTitleImageFile() const {
    return DATA_PREFIX "invido/images/titlecredits.png";
}

const char* GameSelectorInvido::GetSceneBackgroundFile(
    SceneBackgroundContext context) const {
    if (context == SceneBackgroundContext::MainScreen) {
        return DATA_PREFIX "invido/images/modify_01.jpg";
    }
    if (context == SceneBackgroundContext::GameScreen) {
        return DATA_PREFIX "invido/images/im000740.jpg";
    }
    return NULL;
}

void GameSelectorInvido::InitializeGameSettings() {
    GameSettings* settings = GameSettings::GetSettings();
    settings->BackgroundType = BackgroundTypeEnum::Image;
    settings->GameOptions[GAMESET::SceneBackgroundOptionKey] = "Benz";
}

void GameSelectorInvido::ApplyLoadedSettings() {
    GameSettings* settings = GameSettings::GetSettings();
    if (settings->BackgroundType != BackgroundTypeEnum::Green) {
        settings->BackgroundType = BackgroundTypeEnum::Image;
    }
    settings->GameOptions[GAMESET::SceneBackgroundOptionKey] = "Benz";
}

GameSelector* CreateGameSelector() { return new GameSelectorInvido(); }
