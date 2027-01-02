#ifndef _C_CORETRESSETTEDEF_H_
#define _C_CORETRESSETTEDEF_H_

#include <SDL3/SDL.h>

#include <vector>

namespace tressette {

enum eGameConst {
    PLAYER_ME = 0,
    PLAYER_OPPONENT = 1,
    PLAYER_PARTNER = 2,
    PLAYER_OPPONENT_2 = 3,
    NUM_CARDS = 40,
    NUM_CARDS_SUIT = 10,
    NUM_SUITS = 4,
    NUM_CARDS_HAND = 10,
    NUM_HANDS = 10,
    NUM_CARDS_PLAYED = 4,
    NUM_PLAYERS = 4,
    NUM_TEAMS = 2,
    SCORE_GOAL = 33,
    SCORE_GOAL_ROMANA = 41,
    NOT_VALID_INDEX = 255,
    PLAYER1 = 0,
    PLAYER2 = 1,
    PLAYER3 = 2,
    PLAYER4 = 3
};
enum ePartitaStatus {
    WAIT_NEW_PARTITA = 0,
    PARTITA_ONGOING = 1,
    PARTITA_END = 2
};
enum eGiocataStatus { WAIT_NEW_GIOCATA = 0, GIOCATA_ONGOING = 1 };
enum eManoStatus {
    MNST_WAIT_NEW_MANO = 0,
    MNST_WAIT_PLAY_PLAYER_1 = 1,
    MNST_WAIT_PLAY_PLAYER_2 = 2,
    MNST_WAIT_PLAY_PLAYER_3 = 3,
    MNST_WAIT_PLAY_PLAYER_4 = 4,
    MNST_MANO_END = 5
};
enum eGameLevel {
    DUMMY = 0,
    BEGINNER = 1,
    STANDARD = 2,
    ADVANCED = 3,
    NIGHTMARE = 4
};
enum eTypeOfPLayer { PT_LOCAL, PT_MACHINE, PT_AUTO };

// They change the signals. Romana also ends the match with the good games
enum eVariant {
    VR_BREDA = 0,
    VR_NEUTRA = 1,
    VR_CHITARELLA = 2,
    VR_ROMANA = 3,
    NUM_VARIANTS = 4
};

// The recordings contain the numbers: a new signal goes at the end
enum eSayPlayer {
    SP_VOLO = 0,
    SP_BUSSO_LAMIGLIORE = 1,
    SP_STRISCIO_NEHOTANTE = 2,
    SP_PUNTO_ANCORAUNA = 3,
    SP_VIA_DAQUESTOGIOCO = 4,
    SP_HO_ILTRE = 5,
    SP_HO_ILDUE = 6,
    SP_HO_ASSO = 7,
    SP_LISCIO_NEHOANCORAPIUBASSE = 8,
    SP_PIOMBO = 9,
    SP_LAMIGLIORE = 10,
    SP_VOGLIO_ILVENTICINQUE = 11,
    SP_HO_ILVENTICINQUE = 12,
    SP_BUSSO_ILTRE = 13,
    SP_RIBUSSO_ILDUE = 14,
    SP_ALTRA_CARTA = 15,
    SP_ALTRE_DUE = 16,
    SP_ALTRE_TRE = 17,
    SP_ALTRE_LUNGO = 18,
    SP_PIOMBO_UNPALO = 19,
    SP_PIOMBO_DUEPALI = 20,
    SP_PIOMBO_TREPALI = 21
};

inline const char* GeteSayPlayerToString(eSayPlayer say) {
    switch (say) {
        case SP_VOLO:
            return "SP_VOLO";
        case SP_BUSSO_LAMIGLIORE:
            return "SP_BUSSO_LAMIGLIORE";
        case SP_STRISCIO_NEHOTANTE:
            return "SP_STRISCIO_NEHOTANTE";
        case SP_PUNTO_ANCORAUNA:
            return "SP_PUNTO_ANCORAUNA";
        case SP_VIA_DAQUESTOGIOCO:
            return "SP_VIA_DAQUESTOGIOCO";
        case SP_HO_ILTRE:
            return "SP_HO_ILTRE";
        case SP_HO_ILDUE:
            return "SP_HO_ILDUE";
        case SP_HO_ASSO:
            return "SP_HO_ASSO";
        case SP_LISCIO_NEHOANCORAPIUBASSE:
            return "SP_LISCIO_NEHOANCORAPIUBASSE";
        case SP_PIOMBO:
            return "SP_PIOMBO";
        case SP_LAMIGLIORE:
            return "SP_LAMIGLIORE";
        case SP_VOGLIO_ILVENTICINQUE:
            return "SP_VOGLIO_ILVENTICINQUE";
        case SP_HO_ILVENTICINQUE:
            return "SP_HO_ILVENTICINQUE";
        case SP_BUSSO_ILTRE:
            return "SP_BUSSO_ILTRE";
        case SP_RIBUSSO_ILDUE:
            return "SP_RIBUSSO_ILDUE";
        case SP_ALTRA_CARTA:
            return "SP_ALTRA_CARTA";
        case SP_ALTRE_DUE:
            return "SP_ALTRE_DUE";
        case SP_ALTRE_TRE:
            return "SP_ALTRE_TRE";
        case SP_ALTRE_LUNGO:
            return "SP_ALTRE_LUNGO";
        case SP_PIOMBO_UNPALO:
            return "SP_PIOMBO_UNPALO";
        case SP_PIOMBO_DUEPALI:
            return "SP_PIOMBO_DUEPALI";
        case SP_PIOMBO_TREPALI:
            return "SP_PIOMBO_TREPALI";
    }
    return "UNKNOWN_eSayPlayer";
}

enum eDeclGoodGame {
    TRE_TRE = 0,
    TRE_DUE = 1,
    TRE_ASSI = 2,
    QUATTRO_TRE = 3,
    QUATTRO_DUE = 4,
    QUATTRO_ASSI = 5,
    NAPOLETANA = 6
};

inline const char* GeteDeclGoodGameToString(eDeclGoodGame goodGame) {
    switch (goodGame) {
        case TRE_TRE:
            return "TRE_TRE";
        case TRE_DUE:
            return "TRE_DUE";
        case TRE_ASSI:
            return "TRE_ASSI";
        case QUATTRO_TRE:
            return "QUATTRO_TRE";
        case QUATTRO_DUE:
            return "QUATTRO_DUE";
        case QUATTRO_ASSI:
            return "QUATTRO_ASSI";
        case NAPOLETANA:
            return "NAPOLETANA";
    }
    return "UNKNOWN_eDeclGoodGame";
}

// suitIx is the missing suit for three of a kind, the suit of the combination
// for a napoletana, NOT_VALID_INDEX for four of a kind
struct GoodGameDetail {
    eDeclGoodGame goodGame;
    Uint8 suitIx;
    bool operator==(const GoodGameDetail& r) const {
        return goodGame == r.goodGame && suitIx == r.suitIx;
    }
};

typedef std::vector<eSayPlayer> VCT_COMMANDS;
typedef std::vector<GoodGameDetail> VCT_GOODGAMEDETAIL;

}  // namespace tressette
#endif
