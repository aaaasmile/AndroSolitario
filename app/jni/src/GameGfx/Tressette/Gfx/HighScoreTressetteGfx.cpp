#include "HighScoreTressetteGfx.h"

#include <memory.h>
#include <stdint.h>
#include <stdlib.h>

#include <algorithm>

#include "Config.h"
#include "Fading.h"
#include "GameSettings.h"
#include "GfxUtil.h"
#include "MusicManager.h"

#if PLATFORM_EMS
#include <emscripten.h>

#include <iostream>
#include <sstream>
#include <vector>
#else
static char g_filepath[1024];
#endif

using namespace tressette;

HighScoreTressetteGfx::HighScoreTressetteGfx() {
    _p_FadeAction = new FadeAction();
    _p_surfScreen = NULL;
    _p_SurfTitle = NULL;
    _fnUpdateScreen.tc = NULL;
    _fnUpdateScreen.self = NULL;
    _p_GameSettings = NULL;
    _p_MusicManager = NULL;
    _lastUpTimestamp = 0;
    _state = HighScoreTressetteGfx::READY_TO_START;

    for (uint16_t k = 0; k < NUMOFSCORE; k++) {
        _scoreInfo[k].Wins = 0;
        _scoreInfo[k].Losts = 0;
        _scoreInfo[k].Name = "Re Tressette";
    }
}

HighScoreTressetteGfx::~HighScoreTressetteGfx() {
    TRACE_DEBUG("HighScoreTressetteGfx destructor\n");
    delete _p_FadeAction;
}

#if PLATFORM_EMS
// The prefix high_tressette_ avoids a clash with the Solitario scores (high_),
// as localStorage is shared by all games served from the same origin.
static std::string loadGameHighScoreTressetteGfx(const char* key,
                                                 const char* defaultValue) {
    char js_command[256];
    snprintf(js_command, sizeof(js_command),
             "localStorage.getItem('high_tressette_%s') || '%s'", key,
             defaultValue);
    const char* result = emscripten_run_script_string(js_command);
    return result != NULL ? std::string(result) : std::string(defaultValue);
}

static void saveGameHighScoreTressetteGfx(const char* key, const char* value) {
    char js_cmd[256];
    snprintf(js_cmd, sizeof(js_cmd),
             "localStorage.setItem('high_tressette_%s', '%s')", key, value);
    emscripten_run_script(js_cmd);
}

std::vector<std::string> splitString(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::istringstream iss(str);
    std::string token;

    while (std::getline(iss, token, delimiter)) {
        tokens.push_back(token);
    }

    return tokens;
}
#endif

LPErrInApp HighScoreTressetteGfx::Save() {
#if PLATFORM_EMS
    TRACE_DEBUG(
        "[saveGameHighScoreTressetteGfx] save highscore in the browser storage "
        "\n");
    for (int k = 0; k < NUMOFSCORE; k++) {
        std::string kstr = std::to_string(k);
        std::string val = _scoreInfo[k].Name + ":" +
                          std::to_string(_scoreInfo[k].Wins) + ":" +
                          std::to_string(_scoreInfo[k].Losts);
        saveGameHighScoreTressetteGfx(kstr.c_str(), val.c_str());
    }
#else
    LPGameSettings pGameSettings = GameSettings::GetSettings();
    if (pGameSettings->SettingsDir == "" || pGameSettings->GameName == "") {
        return ERR_UTIL::ErrorCreate("User dir for high score is not defined");
    }

    snprintf(g_filepath, sizeof(g_filepath), "%s/%s-score.bin",
             pGameSettings->SettingsDir.c_str(),
             pGameSettings->GameName.c_str());
    TRACE("OS File system: Save high score in file %s\n", g_filepath);

    SDL_IOStream* dst = SDL_IOFromFile(g_filepath, "wb");
    if (dst == 0) {
        return ERR_UTIL::ErrorCreate("Unable to save high score file %s",
                                     g_filepath);
    }

    for (int k = 0; k < NUMOFSCORE; k++) {
        char name[16];
        memset(name, 0, 16);
        memcpy(name, _scoreInfo[k].Name.c_str(), 15);
        int numWritten = SDL_WriteIO(dst, name, 16);
        if (numWritten < 1) {
            return ERR_UTIL::ErrorCreate("SDL_RWwrite name highscore %s\n",
                                         SDL_GetError());
        }
        if (SDL_WriteU16LE(dst, _scoreInfo[k].Wins) == 0) {
            return ERR_UTIL::ErrorCreate("SDL_RWwrite wins highscore %s\n",
                                         SDL_GetError());
        }
        if (SDL_WriteU16LE(dst, _scoreInfo[k].Losts) == 0) {
            return ERR_UTIL::ErrorCreate("SDL_RWwrite losts highscore %s\n",
                                         SDL_GetError());
        }
    }
    SDL_CloseIO(dst);
#endif
    return NULL;
}

// Ranking: more wins first, then fewer losts.
static bool isBetterScore(uint16_t winsA, uint16_t lostsA, uint16_t winsB,
                          uint16_t lostsB) {
    if (winsA != winsB) {
        return winsA > winsB;
    }
    return lostsA < lostsB;
}

void HighScoreTressetteGfx::sortScores() {
    std::stable_sort(_scoreInfo, _scoreInfo + NUMOFSCORE,
                     [](const ScoreInfo& a, const ScoreInfo& b) {
                         return isBetterScore(a.Wins, a.Losts, b.Wins, b.Losts);
                     });
}

// Returns the index of the entry for name. An existing entry is reused; a new
// one takes a free slot (Wins == 0 and Losts == 0) or replaces the last ranked
// entry when the new score is better. Returns -1 if the name does not fit.
int HighScoreTressetteGfx::findOrAddPlayer(const std::string& name,
                                           bool isWin) {
    // The file format stores at most 15 characters of the name
    std::string storedName = name.substr(0, 15);
    for (int i = 0; i < NUMOFSCORE; i++) {
        if (_scoreInfo[i].Name == storedName) {
            return i;
        }
    }
    int ix = -1;
    for (int i = 0; i < NUMOFSCORE; i++) {
        if (_scoreInfo[i].Wins == 0 && _scoreInfo[i].Losts == 0) {
            ix = i;
            break;
        }
    }
    if (ix == -1) {
        sortScores();
        int last = NUMOFSCORE - 1;
        uint16_t newWins = isWin ? 1 : 0;
        uint16_t newLosts = isWin ? 0 : 1;
        if (!isBetterScore(newWins, newLosts, _scoreInfo[last].Wins,
                           _scoreInfo[last].Losts)) {
            return -1;
        }
        ix = last;
    }
    _scoreInfo[ix].Name = storedName;
    _scoreInfo[ix].Wins = 0;
    _scoreInfo[ix].Losts = 0;
    return ix;
}

LPErrInApp HighScoreTressetteGfx::SaveScoreWin(const std::string& playerName) {
    int ix = findOrAddPlayer(playerName, true);
    if (ix == -1) {
        TRACE("No high score slot for winner %s\n", playerName.c_str());
        return NULL;
    }
    TRACE("Saving win for player %s\n", playerName.c_str());
    if (_scoreInfo[ix].Wins < UINT16_MAX) {
        _scoreInfo[ix].Wins++;
    }
    sortScores();
    return Save();
}

LPErrInApp HighScoreTressetteGfx::SaveScoreLost(const std::string& playerName) {
    int ix = findOrAddPlayer(playerName, false);
    if (ix == -1) {
        TRACE("No high score slot for loser %s\n", playerName.c_str());
        return NULL;
    }
    TRACE("Saving lost for player %s\n", playerName.c_str());
    if (_scoreInfo[ix].Losts < UINT16_MAX) {
        _scoreInfo[ix].Losts++;
    }
    sortScores();
    return Save();
}

LPErrInApp HighScoreTressetteGfx::Load() {
#if PLATFORM_EMS
    TRACE_DEBUG("[loadGameHighScoreTressetteGfx] from the browser storage \n");
    for (int k = 0; k < NUMOFSCORE; k++) {
        std::string kstr = std::to_string(k);
        std::string result = loadGameHighScoreTressetteGfx(kstr.c_str(), "");
        if (result == "") {
            TRACE_DEBUG("No high score in storage found, use defaults \n");
            return NULL;
        }
        std::string name = "";
        int wins = 0;
        int losts = 0;
        std::vector<std::string> parts = splitString(result, ':');
        if (parts.size() >= 2) {
            name = parts[0];
            wins = std::stoi(parts[1]);
            if (parts.size() >= 3) {
                losts = std::stoi(parts[2]);
            }
        }
        _scoreInfo[k].Name = name;
        _scoreInfo[k].Wins = wins;
        _scoreInfo[k].Losts = losts;
    }
#else
    LPGameSettings pGameSettings = GameSettings::GetSettings();

    snprintf(g_filepath, sizeof(g_filepath), "%s/%s-score.bin",
             pGameSettings->SettingsDir.c_str(),
             pGameSettings->GameName.c_str());
    TRACE("OS File system: Load high score in file %s\n", g_filepath);
    SDL_IOStream* src = SDL_IOFromFile(g_filepath, "rb");
    if (src == 0) {
        TRACE("No score file found, ignore it and use default\n");
        return NULL;
    }

    for (int k = 0; k < 10; k++) {
        char name[16];
        uint16_t wins = 0;
        uint16_t losts;
        if (SDL_ReadIO(src, &name, 16) == 0) {
            return ERR_UTIL::ErrorCreate(
                "SDL_RWread on highscore file error (file %s): %s\n",
                g_filepath, SDL_GetError());
        }
        if (!SDL_ReadU16LE(src, &wins)) {
            return ERR_UTIL::ErrorCreate(
                "SDL_RWread on highscore file error (file %s): %s\n",
                g_filepath, SDL_GetError());
        }
        if (!SDL_ReadU16LE(src, &losts)) {
            return ERR_UTIL::ErrorCreate(
                "SDL_RWread on highscore file error (file %s): %s\n",
                g_filepath, SDL_GetError());
        }

        _scoreInfo[k].Name = name;
        _scoreInfo[k].Wins = wins;
        _scoreInfo[k].Losts = losts;
    }
    SDL_CloseIO(src);
#endif
    return NULL;
}

LPErrInApp HighScoreTressetteGfx::HandleEvent(SDL_Event* pEvent) {
    if (_state != HighScoreTressetteGfx::IN_PROGRESS &&
        _state != HighScoreTressetteGfx::IN_PROGRESS_WAIT) {
        return NULL;
    }
    if (pEvent->type == SDL_EVENT_KEY_DOWN) {
        if (pEvent->key.key == SDLK_ESCAPE || pEvent->key.key == SDLK_RETURN) {
            _state = HighScoreTressetteGfx::DONE;
        }
    }
    if (pEvent->type == SDL_EVENT_FINGER_DOWN) {
        _state = HighScoreTressetteGfx::DONE;
    }
    if (pEvent->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (_ignoreMouseEvent) {
            return NULL;
        }
        _state = HighScoreTressetteGfx::DONE;
    }
    return NULL;
}

LPErrInApp HighScoreTressetteGfx::HandleIterate(bool& done) {
    SDL_Rect src, dest;
    if (_state == HighScoreTressetteGfx::READY_TO_START) {
        return NULL;
    }
    if (_state == HighScoreTressetteGfx::WAIT_FOR_FADING) {
        if (_p_FadeAction->IsInProgress()) {
            _p_FadeAction->Iterate();
            return NULL;
        }
        TRACE("HighScoreTressetteGfx - fade end, next state is %d \n",
              _stateAfter);
        if (_state == _stateAfter) {
            return ERR_UTIL::ErrorCreate(
                "Next state could not be WAIT_FOR_FADING\n");
        }
        _state = _stateAfter;
        return NULL;
    }

    if (_state == HighScoreTressetteGfx::INIT) {
        TRACE("HighScoreTressetteGfx Init \n");
        if (!_ignoreMouseEvent) {
            TRACE("HighScoreTressetteGfx Init - fade start \n");
            _p_FadeAction->Fade(_p_surfScreen, _p_surfScreen, 2, true,
                                _fnUpdateScreen, NULL);
            _state = HighScoreTressetteGfx::WAIT_FOR_FADING;
            _stateAfter = HighScoreTressetteGfx::IN_PROGRESS;
        } else {
            _p_FadeAction->InstantFade(_p_surfScreen);
            _state = HighScoreTressetteGfx::IN_PROGRESS;
        }
        _p_MusicManager->PlayMusic(MusicManager::MUSIC_CREDITS_SND,
                                   MusicManager::LOOP_ON);
        return NULL;
    }

    if (_state == HighScoreTressetteGfx::IN_PROGRESS) {
        dest.x = (_p_surfScreen->w - _p_SurfTitle->w) / 2;
        dest.y = 0;
        dest.w = _p_SurfTitle->w;
        dest.h = _p_SurfTitle->h;

        SDL_BlitSurface(_p_SurfTitle, NULL, _p_surfScreen, &dest);

        src.x = 0;
        src.y = (_p_SurfTitle->h) + 2;
        src.w = _p_surfScreen->w;
        src.h = _p_surfScreen->h - (_p_SurfTitle->h);

        dest.x = 0;
        dest.y = (_p_SurfTitle->h);
        dest.w = src.w;
        dest.h = src.h;

        SDL_BlitSurface(_p_surfScreen, &src, _p_surfScreen, &dest);

        dest.x = 0;
        dest.y = (_p_surfScreen->h) - 2;
        dest.w = _p_surfScreen->w;
        dest.h = 2;

        SDL_FillSurfaceRect(
            _p_surfScreen, &dest,
            SDL_MapRGB(SDL_GetPixelFormatDetails(_p_surfScreen->format), NULL,
                       0, 0, 0));

        int ax = 70;
        int bx = 300;
        int cx = 100;
        int dx = 30;
        int ex = 50;
        int xIni = (_p_surfScreen->w - (ax + bx + cx + dx + ex)) / 2;
        int yIni = 200;
        int xOff, yOff;
        char buff[256];
        xOff = 0;
        yOff = 0;
        TTF_Font* pFont = _p_GameSettings->GetFontDjvBig();
        TTF_Font* pFont2 = _p_GameSettings->GetFontDjvSmall();
        LPLanguages pLanguages = _p_GameSettings->GetLanguageMan();

        xOff += ax;
        SDL_Color txtColor = GFX_UTIL_COLOR::Gray;
        GFX_UTIL::DrawString(_p_surfScreen,
                             pLanguages->GetCStringId(Languages::NAME),
                             xIni + xOff, yIni + yOff, txtColor, pFont2);
        xOff += bx;
        GFX_UTIL::DrawString(_p_surfScreen,
                             pLanguages->GetCStringId(Languages::WINS),
                             xIni + xOff, yIni + yOff, txtColor, pFont2);
        xOff += cx;
        GFX_UTIL::DrawString(_p_surfScreen,
                             pLanguages->GetCStringId(Languages::LOSTS),
                             xIni + xOff, yIni + yOff, txtColor, pFont2);
        yOff += dx;
        xOff = 0;

        for (int i = 0; i < NUMOFSCORE; i++) {
            snprintf(buff, sizeof(buff), "#%d", i + 1);
            if (i == 0) {
                txtColor = GFX_UTIL_COLOR::Red;
            } else if (i == 1) {
                txtColor = GFX_UTIL_COLOR::Orange;
            } else if (i == 2) {
                txtColor = GFX_UTIL_COLOR::Green;
            } else {
                txtColor = GFX_UTIL_COLOR::White;
            }
            GFX_UTIL::DrawString(_p_surfScreen, buff, xIni + xOff, yIni + yOff,
                                 txtColor, pFont);
            xOff += ax;
            GFX_UTIL::DrawString(_p_surfScreen, _scoreInfo[i].Name.c_str(),
                                 xIni + xOff, yIni + yOff, txtColor, pFont);
            xOff += bx;
            snprintf(buff, sizeof(buff), "%d", _scoreInfo[i].Wins);
            GFX_UTIL::DrawString(_p_surfScreen, buff, xIni + xOff, yIni + yOff,
                                 txtColor, pFont);
            xOff += cx;
            snprintf(buff, sizeof(buff), "%d", _scoreInfo[i].Losts);
            GFX_UTIL::DrawString(_p_surfScreen, buff, xIni + xOff, yIni + yOff,
                                 txtColor, pFont);
            yOff += ex;
            xOff = 0;
        }

        _state = HighScoreTressetteGfx::IN_PROGRESS_WAIT;
        // TRACE_DEBUG("[HandleIterate] next state is IN_PROGRESS_WAIT \n");
    }
    if (_state == HighScoreTressetteGfx::IN_PROGRESS_WAIT) {
        Uint64 now_time = SDL_GetTicks();
        if (_lastUpTimestamp + 30 > now_time) {
            // TRACE_DEBUG("Ignore iteration because too fast \n");
            return NULL;
        }
        _lastUpTimestamp = now_time;

        (_fnUpdateScreen.tc)->UpdateScreen(_fnUpdateScreen.self, _p_surfScreen);

        uint32_t elapsed_sec = (now_time / 1000) - (_start_time / 1000);
        if (elapsed_sec > 20) {
            TRACE_DEBUG("after 20 sec, time to exit from high score\n");
            _state = HighScoreTressetteGfx::DONE;
            return NULL;
        }

        return NULL;
    }

    if (_state == HighScoreTressetteGfx::DONE) {
        TRACE("HighScoreTressetteGfx done \n");
        _p_FadeAction->Fade(_p_surfScreen, _p_surfScreen, 1, true,
                            _fnUpdateScreen, NULL);
        _state = HighScoreTressetteGfx::WAIT_FOR_FADING;
        _stateAfter = HighScoreTressetteGfx::TERMINATED;
        return NULL;
    }

    if (_state == HighScoreTressetteGfx::TERMINATED) {
        TRACE("HighScoreTressetteGfx terminated \n");
        done = true;
        _state = HighScoreTressetteGfx::READY_TO_START;
        return NULL;
    }

    return NULL;
}

LPErrInApp HighScoreTressetteGfx::Show(SDL_Surface* p_surf_screen,
                                       SDL_Surface* pSurfTitle,
                                       UpdateScreenCb& fnUpdateScreen) {
    TRACE("HighScoreTressetteGfx Show \n");
    _fnUpdateScreen = fnUpdateScreen;
    _p_surfScreen = p_surf_screen;
    _p_SurfTitle = pSurfTitle;
    _start_time = SDL_GetTicks();
    _lastUpTimestamp = _start_time;

    _p_GameSettings = GameSettings::GetSettings();
    _p_MusicManager = _p_GameSettings->GetMusicManager();
    _ignoreMouseEvent =
        _p_GameSettings->InputType == InputTypeEnum::TouchWithoutMouse;
    _state = HighScoreTressetteGfx::INIT;
    return NULL;
}

void HighScoreTressetteGfx::UpdateScreen(SDL_Surface* pScreen) {
    if (pScreen == NULL)
        return;
    TRACE("HighScoreTressetteGfx::UpdateScreen\n");
    _p_surfScreen = pScreen;
}
