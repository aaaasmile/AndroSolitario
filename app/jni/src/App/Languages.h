#ifndef __CLANGUAGES__H__
#define __CLANGUAGES__H__

#include <string>

class Languages {
   public:
    enum eLangId { LANG_ITA = 0, LANG_DIAL_BREDA, LANG_ENG, TOT_LANG };
    enum eStringID {
        ID_START = 0,
        ID_LANGUAGESEL,
        ID_HIGHSCORE,
        ID_VIDEOSET,
        ID_MAINMENU,
        ID_EXIT,
        ID_CHOOSELEVEL,
        ID_BACKMAINMENU,
        ID_EASY,
        ID_HARD,
        ID_HARDER,
        ID_BACK,
        ID_SELECTDISPLAYSETTINGS,
        ID_INVIDO,
        ID_CHOOSELANGUA,
        ID_ITALIANO,
        ID_ENGLISH,
        ID_DIALETMN,
        ID_ANONIM,
        ID_PUSHBUTTON,
        ID_CMD_UNKNOWN,
        ID_CMD_HELP,
        ID_CMD_CHATWELCOME,
        ID_CMD_CHATLIST,
        ID_SOLITARIO,
        ID_DECKNAME,
        ID_CHOOSEDECK,
        ID_PIACENTINA,
        ID_BERGAMO,
        ID_BOLOGNA,
        ID_GENOVA,
        ID_MILANO,
        ID_NAPOLI,
        ID_PIEMONTE,
        ID_ROMAGNA,
        ID_SARDEGNA,
        ID_SICILIA,
        ID_TOSCANA,
        ID_TRENTO,
        ID_TREVISO,
        ID_TRIESTE,
        ID_SOUNDOPT,
        ID_ABILITATO,
        ID_DISABILITATO,
        ID_CREDITS,
        ID_MEN_OPTIONS,
        ID_MN_HELP,
        ID_OK,
        ID_CANCEL,
        ID_NEWGAME,
        ID_CHOOSEBACKGROUND,
        ID_COMMESSAGGIO,
        ID_MANTOVA,
        ID_BLACK,
        ID_SCORE,
        ID_YES,
        ID_NO,
        ASK_NEWGAME,
        ASK_QUIT,
        FINAL_SCORE,
        POINTS,
        NAME,
        CARDDECK,
        ON,
        OFF,
        PLEASE_ENTER_NAME,
        ID_S_PATA,
        ID_S_CANELA,
        ID_S_INVIDO,
        ID_S_TRASMAS,
        ID_S_TRASMASNOEF,
        ID_S_FUERAJEUQ,
        ID_S_PARTIDA,
        ID_S_BT_AMONTE,
        ID_S_BT_INVIDO,
        ID_S_BT_TRASMAS,
        ID_S_BT_TRASMASNOEF,
        ID_S_BT_FUERAJEUQ,
        ID_S_BT_PARTIDA,
        ID_S_BT_VABENE,
        ID_S_BT_VADOVIA,
        ID_S_BT_CHIAMADIPIU,
        ID_S_BT_NO,
        ID_S_BT_GIOCA,
        ID_S_BT_VADODENTRO,
        ID_S_BT_CHIAMA_BORTOLO,
        ID_S_AMONTE,
        ID_S_GIOCATA_AMONTE,
        ID_S_GIOCATA_PATTA,
        ID_S_VABENE,
        ID_S_VADOVIA,
        ID_S_CHIAMADIPIU,
        ID_S_NO,
        ID_S_GIOCA,
        ID_S_VADODENTRO,
        WINS,
        LOSTS,
        ID_BENZ,
        ID_GREEN,
        ID_CHOOSEGAMEBACKGROUND,
        ID_INV_MATCHEND,
        ID_INV_WINNER,
        ID_INV_POSTA,
        ID_INV_PUNTO,
        ID_INV_PUNTI,
        ID_INV_GIOCWIN,
        TOT_STRINGS
    };

   public:
    Languages();
    void SetLang(eLangId eVal) { _eLangid = eVal; }
    eLangId GetLang() { return _eLangid; }
    std::string GetStringId(eStringID eId);
    const char* GetCStringId(eStringID eId);

   private:
    eLangId _eLangid;
    std::string _mtxLangString[TOT_LANG][TOT_STRINGS];
};

typedef Languages* LPLanguages;

#endif
