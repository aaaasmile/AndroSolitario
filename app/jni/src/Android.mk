LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := main

SDL_PATH := ../SDL
SDLIMAGE_PATH := ../SDL_image
SDLMIXER_PATH := ../SDL_mixer
SDLTTF_PATH := ../SDL_ttf
APP_PATH := ./App
COMPGFX_PATH := ./CompGfx
GAMEGFX_PATH := ./GameGfx
ANDRO_SPEC_PATH := ./Android

LOCAL_C_INCLUDES := $(LOCAL_PATH) \
                    $(LOCAL_PATH)/$(SDL_PATH)/include \
                    $(LOCAL_PATH)/$(SDLIMAGE_PATH) \
                    $(LOCAL_PATH)/$(SDLMIXER_PATH)/include \
                    $(LOCAL_PATH)/$(SDLTTF_PATH)/include \
                    $(LOCAL_PATH)/$(APP_PATH) \
                    $(LOCAL_PATH)/$(COMPGFX_PATH) \
                    $(LOCAL_PATH)/$(GAMEGFX_PATH) \
                    $(LOCAL_PATH)/$(ANDRO_SPEC_PATH) \

# Add your application source files here...
LOCAL_SRC_FILES := $(APP_PATH)/Main.cpp \
			$(APP_PATH)/CardRegionGfx.cpp \
            $(APP_PATH)/CardStackGfx.cpp \
            $(APP_PATH)/CurrentTime.cpp \
            $(APP_PATH)/MusicManager.cpp \
            $(APP_PATH)/AppGfx.cpp \
            $(APP_PATH)/CardGfx.cpp \
            $(APP_PATH)/DeckType.cpp \
            $(APP_PATH)/DeckLoader.cpp \
            $(APP_PATH)/GameSettings.cpp \
            $(APP_PATH)/GfxUtil.cpp \
            $(APP_PATH)/Languages.cpp \
            $(APP_PATH)/Fading.cpp \
            $(APP_PATH)/ErrorInfo.cpp \
            $(APP_PATH)/MenuMgr.cpp \
            $(APP_PATH)/TraceService.cpp \
            $(APP_PATH)/GameHelp.cpp \
            $(COMPGFX_PATH)/LabelLinkGfx.cpp \
            $(COMPGFX_PATH)/ButtonGfx.cpp \
            $(COMPGFX_PATH)/ExpanderGfx.cpp \
            $(COMPGFX_PATH)/BalloonGfx.cpp \
            $(COMPGFX_PATH)/PopUpMenuGfx.cpp \
            $(COMPGFX_PATH)/CheckBoxGfx.cpp \
            $(COMPGFX_PATH)/ComboGfx.cpp \
            $(COMPGFX_PATH)/MesgBoxGfx.cpp \
            $(COMPGFX_PATH)/LabelGfx.cpp \
            $(COMPGFX_PATH)/TextInputGfx.cpp \
            $(COMPGFX_PATH)/KeyboardGfx.cpp \
            $(ANDRO_SPEC_PATH)/AndroTrace.cpp

# Game selection: INVIDOPRJ=1 is set by the invido flavor in app/build.gradle
ifeq ($(INVIDOPRJ),1)
INVIDO_PATH := $(GAMEGFX_PATH)/Invido
LOCAL_SRC_FILES += $(INVIDO_PATH)/Gfx/CreditsInvidoView.cpp \
            $(INVIDO_PATH)/Gfx/OptionsInvidoGfx.cpp \
            $(INVIDO_PATH)/Gfx/HighScoreInvidoGfx.cpp \
            $(INVIDO_PATH)/Gfx/GameSelectorInvido.cpp \
            $(INVIDO_PATH)/Gfx/InvidoGfx.cpp \
            $(INVIDO_PATH)/Core/AlgPlayer.cpp \
            $(INVIDO_PATH)/Core/AlgPlayerAuto.cpp \
            $(INVIDO_PATH)/Core/CardSpec.cpp \
            $(INVIDO_PATH)/Core/GameActionRecorder.cpp \
            $(INVIDO_PATH)/Core/GameActionReplayer.cpp \
            $(INVIDO_PATH)/Core/Giocata.cpp \
            $(INVIDO_PATH)/Core/InvidoCore.cpp \
            $(INVIDO_PATH)/Core/Mano.cpp \
            $(INVIDO_PATH)/Core/MatchStateWithScore.cpp \
            $(INVIDO_PATH)/Core/Partita.cpp \
            $(INVIDO_PATH)/Core/Mazzo.cpp \
            $(INVIDO_PATH)/Core/Player.cpp \
            $(INVIDO_PATH)/Core/PlayersOnTable.cpp \
            $(INVIDO_PATH)/Core/PlayerStatistic.cpp \
            $(INVIDO_PATH)/Core/Probability.cpp \
            ./Lib/Json/Json.cpp
else
LOCAL_SRC_FILES += $(GAMEGFX_PATH)/Solitario/SolitarioGfx.cpp \
            $(GAMEGFX_PATH)/Solitario/OptionsSolitarioGfx.cpp \
            $(GAMEGFX_PATH)/Solitario/GameSelectorSolitario.cpp \
            $(GAMEGFX_PATH)/Solitario/CreditsSolitarioView.cpp \
            $(GAMEGFX_PATH)/Solitario/HighScoreSolitarioGfx.cpp
endif

LOCAL_SHARED_LIBRARIES := SDL3 SDL3_ttf SDL3_mixer SDL3_image 

LOCAL_CFLAGS += -DANDROID -DUSE_EMPTY_DATA_PREFIX
ifeq ($(INVIDOPRJ),1)
LOCAL_CFLAGS += -DINVIDOPRJ
endif
# trace in logcat only for the debug build
ifeq ($(NDK_DEBUG),1)
LOCAL_CFLAGS += -DTRACEINSERVICE -D_DEBUG
endif

LOCAL_LDLIBS := -lGLESv1_CM -lGLESv2 -lOpenSLES -llog -landroid

include $(BUILD_SHARED_LIBRARY)
