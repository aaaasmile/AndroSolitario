#include "Config.h"
#include "CreditsTressetteView.h"
#include "GameSelector.h"
#include "GameSettings.h"
#include "HighScoreTressetteGfx.h"
#include "MusicManager.h"
#include "OptionsTressetteGfx.h"
#include "TressetteGfx.h"
#include "TressetteSettings.h"

using namespace tressette;

namespace tressette {

class GameSelectorTressette final : public GameSelector {
   public:
    GameSelectorTressette();
    ~GameSelectorTressette() override;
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

}  // namespace tressette

GameSelectorTressette::GameSelectorTressette() {
    _p_Gfx = NULL;
    _p_OptionsGfx = NULL;
    _p_HighScoreGfx = NULL;
    _p_CreditsGfx = NULL;
    GameSettings* pGameSettings = GameSettings::GetSettings();
    pGameSettings->SetGameTypeGfx(GameTypeEnum::Tressette, "Tressette");
}

GameSelectorTressette::~GameSelectorTressette() {
    delete (TressetteGfx*)_p_Gfx;
    delete (OptionsTressetteGfx*)_p_OptionsGfx;
    delete (HighScoreTressetteGfx*)_p_HighScoreGfx;
    delete (CreditsTressetteView*)_p_CreditsGfx;
}

static LPErrInApp fncBind_HandleEvent(void* self, SDL_Event* pEvent,
                                      const SDL_Point& targetPos) {
    TressetteGfx* pTressetteGfx = (TressetteGfx*)self;
    return pTressetteGfx->HandleEvent(pEvent, targetPos);
}

static LPErrInApp fncBind_HandleIterate(void* self, bool& done) {
    TressetteGfx* pTressetteGfx = (TressetteGfx*)self;
    return pTressetteGfx->HandleIterate(done);
}

static LPErrInApp fncBind_Initialize(void* self, SDL_Surface* pScreen,
                                     UpdateScreenCb& fnUpdateScreen,
                                     SDL_Window* pWindow,
                                     SDL_Surface* pSceneBackground) {
    TressetteGfx* pTressetteGfx = (TressetteGfx*)self;
    return pTressetteGfx->Initialize(pScreen, fnUpdateScreen, pWindow,
                                     pSceneBackground);
}

static void helpText(HelpPage& page, const char* text) {
    page.Items.push_back({HelpItemType::TEXT, text, ""});
}

static void helpParagraph(HelpPage& page) {
    page.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
}

static void helpNewLine(HelpPage& page) {
    page.Items.push_back({HelpItemType::NEW_LINE, "", ""});
}

static void fncBind_GetHelpPagesTressetteENG(void*,
                                             std::vector<HelpPage>& pages) {
    pages.clear();

    HelpPage page;
    page.Title = "Introduction";
    helpText(page,
             "This program is a simulation of the Tressette card game for four "
             "players. It is played in teams: you and your partner, who sits "
             "opposite, against the two opponents at the sides.");
    helpParagraph(page);
    helpText(page, "The other three players are played by the computer.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Playing a card";
    helpText(page,
             "When it is your turn, click on a card with the left mouse button "
             "(or tap it) to select it. Then click on it again to play it, or "
             "click on a signal button to send the signal and play the card.");
    helpParagraph(page);
    helpText(page,
             "To play a card at once, click on it with the right mouse button "
             "or double click on it.");
    helpParagraph(page);
    helpText(page,
             "A sound and the inverted colors tell you that a card is not "
             "admitted: you must follow the suit of the first card, if you "
             "can.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Using the program";
    helpText(page, "The small figure is next to the player whose turn it is.");
    helpParagraph(page);
    helpText(page,
             "The score box shows the points of the two teams and those of the "
             "last hands.");
    helpParagraph(page);
    helpText(
        page,
        "In the options you can change the names of the players, the "
        "deck, the match goal and the variant, and turn off the good games.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Objective and deck";
    helpText(
        page,
        "The match is won by the team that, at the end of a hand, has reached "
        "the match goal (usually 33 points) and has more points than the "
        "other. If the points are equal, another hand is played.");
    helpParagraph(page);
    helpText(page, "The deck has 40 cards, 10 for each player.");
    helpParagraph(page);
    helpText(page,
             "The rank of the cards, from high to low, is: 3, 2, ace, king, "
             "knight (Cavallo), jack (Fante), 7, 6, 5 and 4.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Playing the tricks";
    helpText(page,
             "The first player plays any card. The others, counterclockwise, "
             "must play a card of the same suit, if they have one.");
    helpParagraph(page);
    helpText(page,
             "The highest card of the suit of the first card wins the trick: "
             "cards of other suits never win. The winner of the trick plays "
             "first in the next one.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Points of the hand";
    helpText(page,
             "Each ace is worth 1 point. The 3s, the 2s and the court cards "
             "are worth a third of a point: three of them make one point, the "
             "rest is lost. The other cards are worth nothing.");
    helpParagraph(page);
    helpText(page,
             "The winner of the last trick gets another point. Each hand gives "
             "11 points in all.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Good games";
    helpText(page,
             "In the first trick, before playing the card, the players declare "
             "the combinations they hold. The program does this for you too.");
    helpNewLine(page);
    helpText(page,
             " - Three 3s, three 2s or three aces: 3 points. The missing suit "
             "is also declared.");
    helpText(page, " - Napoletana (ace, 2 and 3 of the same suit): 3 points.");
    helpText(page, " - Four 3s, four 2s or four aces: 4 points.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Signals (1/2)";
    helpText(page,
             "When a card is selected, the buttons send a signal to your "
             "partner and play the card. You can do it in each trick, except "
             "the last one. Signals are never required.");
    helpNewLine(page);
    helpText(page, " - Busso: play your best card of this suit.");
    helpText(page, " - Volo: I have no other cards of this suit.");
    helpText(page, " - Striscio: I still have many cards of this suit.");
    helpText(page, " - Punto: I still have one card of this suit.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Signals (2/2)";
    helpText(page, " - Via: give up this suit.");
    helpText(page,
             " - I have 3, I have 2, I have ace: I hold this card in the "
             "suit I am playing.");
    helpParagraph(page);
    helpText(page, "The opponents hear the signals too.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Variants (1/2)";
    helpText(page,
             "The variant is chosen in the options and changes the signals. "
             "The signals of the previous pages are those of Breda Cisoni, and "
             "you can always send them. In the other variants you see only the "
             "signals that are true for the selected card.");
    helpParagraph(page);
    helpText(page,
             "Neutral: busso (only the first player of the trick), volo, "
             "liscio (I have a lower card of the same suit).");
    helpParagraph(page);
    helpText(
        page,
        "Chitarrella: only the first player of the trick sends signals. Busso, "
        "piombo (I have no other cards of this suit), striscio (the same as "
        "liscio), striscio lungo (I have at least three cards of this suit).");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Variants (2/2)";
    helpText(page,
             "Roman: only the first player of the trick sends signals, and "
             "does not repeat the same signal in the same suit.");
    helpNewLine(page);
    helpText(page, " - La meglio: I have the ace with the 2 or the 3.");
    helpText(page, " - I want the 25: I have the ace, I need the 2 and the 3.");
    helpText(page, " - I have the 25: I have the 2 and the 3.");
    helpText(page, " - Busso: I have the 3. Ribusso: I have the 2.");
    helpText(page,
             " - Volo, one more card, two, three, striscio lungo: how many low "
             "cards I still have.");
    helpText(page, " - Piombo, 1, 2 or 3 suits: how many suits I do not have.");
    helpParagraph(page);
    helpText(page,
             "The match goal is 41 points. If a team reaches it with the good "
             "games after the first trick, the match ends at once.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Breda variant (1/2)";
    helpText(page,
             "The Breda variant is the Tressette played in Breda Cisoni, in "
             "the bar of the cooperative or in the ACLI bar. In this "
             "variant the good games are declared. For a perfect simulation "
             "of the game it is better to set the language to the Breda "
             "dialect, to tell the signals apart more easily.");
    helpNewLine(page);
    helpText(page,
             "The signals are normally made with the hand, and are "
             "sometimes accompanied by a spoken expression. In the program "
             "they are all spoken, even if in the real game no player says "
             "\"I have the 3\", but punches the table while playing the "
             "card.");
    helpNewLine(page);
    helpText(page,
             "On their turn, when playing a card, players can send any "
             "signal, even if it does not match the cards they hold (a "
             "false signal). Signals are never required.");
    helpNewLine(page);
    helpText(page,
             "The game usually ends when a pair reaches the score of 101, "
             "and the losing pair goes to the counter to pay for the "
             "winners' coffee, or calls for a rematch at Briscola, but that "
             "is another game.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Breda variant (2/2)";
    helpText(page, "The signals available in the program are:");
    helpNewLine(page);
    helpText(page,
             " - Busso (Cioca): the player throws the card hard on the "
             "table, because they want the best card from the partner.");
    helpText(page,
             " - Volo: the player spins the card in the air and says "
             "\"volo\". It means that the player is playing their last card "
             "of the suit of the trick.");
    helpText(page,
             " - Striscio lungo: the player slides the card on the table. "
             "It means that they have many cards of the suit of the trick.");
    helpText(page,
             " - Punto: the player points at the card with the thumb and "
             "says \"la punto\", also to avoid confusion with the sign for "
             "the ace. It means that they have only one more card of the "
             "suit of the trick.");
    helpText(page,
             " - Via: the player throws the card away on the table and says "
             "\"via\". It means that the partner must not play the suit "
             "\"thrown away\" by the player who made the sign.");
    helpText(page,
             " - Busso il tre: the player punches the table and says "
             "nothing. It means that they have the 3 of the suit of the "
             "trick.");
    helpText(page,
             " - Busso il due: the player knocks on the table with the "
             "knuckles and says nothing. It means that they have the 2 of "
             "the suit of the trick.");
    helpText(page,
             " - Punta l'asso: the player points at the card with the thumb "
             "and says nothing. It means that they have the ace of the suit "
             "of the trick.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Neutral variant (without a homeland)";
    helpText(page,
             "Since Tressette is a local game, it is difficult to define a "
             "set of rules that suits the north of Italy as well as the "
             "south. Just look at the rules given by Wikipedia.it, or by "
             "Pagat. Actually this variant should not even exist, but as it "
             "is not possible to implement all the variants at once, it is "
             "better to have one that lets you play without any local "
             "rules.");
    helpNewLine(page);
    helpText(page, "These are the supported signals:");
    helpNewLine(page);
    helpText(page, " - Busso: invites the partner to play their best card.");
    helpText(page, " - Volo: the last card of the suit of the trick.");
    helpText(page,
             " - Liscio: when the player has other low cards of the same "
             "suit.");
    helpNewLine(page);
    helpText(page,
             "False signals are not possible, and you can signal your cards "
             "on your turn.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Chitarrella variant (by Domenico Starna)";
    helpText(page,
             "Chitarrella, pseudonym of an unknown author, wrote around "
             "1750 a booklet in macaronic Latin, that is approximate and "
             "used in burlesque works: De regulis Mediatoris, De regulis "
             "ludendi ac solvendi in Tresseptem, De regulis Scoponis. It "
             "has the rules of Mediatore (Tressette for 4 players with the "
             "Monte, as in Terziglio), Tressette and Scopone, which became "
             "proverbial.");
    helpText(page,
             "He listed the declarations admitted in Tressette and in the "
             "similar game of Mediatore:");
    helpNewLine(page);
    helpText(page,
             " - Busso (Buxo): I ask my partner for the best card of the "
             "suit and its return. Examples: if I have a top card (ace, 2 "
             "or 3) with three other cards of the suit. But for "
             "Chitarrella, rule no. 1, you do not call busso with the 3 in "
             "the first trick. It depends on all the ten cards in hand, and "
             "on having top cards in other suits to regain the lead.");
    helpText(page,
             "If I have the ace, the 2 and the king or two other cards of "
             "the suit.");
    helpText(page,
             "If I have the ace, the 3 and the king or two other cards of "
             "the suit.");
    helpText(page,
             "If I have the 2, the 3 and the king or two other cards of the "
             "suit.");
    helpText(page,
             " - Striscio lungo (Striscio prolixo), or Liscio lungo: if I "
             "have many low cards or court cards of the suit, without top "
             "cards (ace, 2, 3).");
    helpText(page,
             " - Striscio (Striscio), or Liscio (Liscio): if I have only "
             "two low cards or court cards of the suit.");
    helpText(page,
             " - Piombo (Plumbo): if the card played is the last one of the "
             "suit.");
    helpNewLine(page);
    helpText(page,
             "Rule no. 29. Numquam ruere in ludendo. Do not be hasty in the "
             "game, that is, think.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette in Rome (by Domenico Starna) (1/5)";
    helpText(page,
             "The match is played to 41 points, including the points of the "
             "good games (Accuse), by four players in pairs, two against "
             "two. If after 2 matches the result is 1 to 1, the deciding "
             "match can be played to 41 or 51 points. The contest between "
             "the two teams ends with a final score of 2 to 0 or 2 to 1. "
             "The second match of the contest can be played with Tressette "
             "or with Briscola a 4 Raggi, which ends when a team has won 4 "
             "hands.");
    helpNewLine(page);
    helpText(page, "Accuse, the declarations of the good games.");
    helpText(page,
             "They can be made by the end of the 1st trick, before the 4 "
             "cards are taken; at the end of the 1st trick, so as not to "
             "give the opponents an advantage. You say for example: "
             "Napoletana in Swords, Three 3s without Batons, or: Three 3s, "
             "Batons missing. Some players do not say the missing suit, "
             "they say it only on request.");
    helpText(page,
             "If at the start of a hand a pair reaches 41 points with the "
             "good games, it goes out and the match ends.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette in Rome (by Domenico Starna) (2/5)";
    helpText(page, "Declarations, or Signals.");
    helpText(page,
             "They can be made in all the first 9 tricks, but only by the "
             "1st player of each trick. When a player makes a declaration "
             "in a suit, the same player does not repeat it in the next "
             "tricks. In the last trick, the 10th, they are useless. The "
             "signals are more numerous than in the classic version of "
             "Chitarrella. They are not required. Good players say that "
             "they play not only with their own 10 cards but also with "
             "those of their partner. Here are the main expressions, which "
             "can also vary.");
    helpNewLine(page);
    helpText(page,
             " - LA MEGLIO, or LA MIGLIORE, or BUSSO LA MEGLIO. I want the "
             "best card and the return in the suit played. I have the ace, "
             "the 2 and at least two low cards, or court cards, of the "
             "suit: I want the 3. I have the ace, the 3 and at least two "
             "low cards, or court cards, of the suit: I want the 2. I play "
             "the highest court card or low card. It corresponds to Busso "
             "in the classic version of Chitarrella.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette in Rome (by Domenico Starna) (3/5)";
    helpText(page,
             " - 25, or HO L'ASSO (I have the ace). I have the ace and at "
             "least three low cards, or court cards, that is four or more "
             "cards with the ace, in the suit: I want the 2 and the 3. I "
             "play the highest card of the suit after the ace. 25 means the "
             "2 and the 3 of the same suit, because in the Primiera of "
             "Scopone the 2 is worth 12 and the 3 is worth 13. Or I have "
             "three cards with the ace and the king: I lead the king and "
             "say 25, so I win with the king or the 2 or the 3 comes out.");
    helpNewLine(page);
    helpText(page,
             " - 25, or VOGLIO L'ASSO (I want the ace). I have the 2, the 3 "
             "and at least two low cards, or court cards, of the suit. I "
             "want to capture the ace. I lead the 3, holding the 2 and low "
             "cards, and try to capture the ace. Saying 25 means asking for "
             "or having the 2 and the 3 of the suit played.");
    helpNewLine(page);
    helpText(page,
             " - PIOMBO A UN PALO, or VOLO A UN GIOCO. I have no cards of "
             "one suit (palo), which is not named. It can also be said "
             "together with another declaration. Example: LA MEGLIO and "
             "PIOMBO A UN PALO. If I have no cards of two suits, I can say "
             "PIOMBO A DUE PALI, and likewise PIOMBO A TRE PALI.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette in Rome (by Domenico Starna) (4/5)";
    helpText(page,
             " - ALTRE DUE CARTE (two more cards), or TERZO LISCIO. I have "
             "two more low cards, or court cards, of the suit besides the "
             "card played. I can say: ALTRE DUE CARTE BUONE, that is sure "
             "to win, if the higher cards of that suit are gone. Likewise I "
             "can say: ALTRE TRE CARTE (or QUATTRO, CINQUE...). If I have "
             "at least four more cards, I can also say STRISCIO LUNGO, or "
             "LUNGO, without saying the number of low cards. I can also "
             "make the gesture of Striscio with the card on the table "
             "without saying the number of cards.");
    helpNewLine(page);
    helpText(page,
             " - UNA ALTRA CARTA (one more card). I have one more low card "
             "or court card of the suit. I can also make the gesture of a "
             "small Striscio with the card on the table. I can say: ALTRA "
             "CARTA BUONA, that is sure to win, if the higher cards of that "
             "suit are gone.");
    helpNewLine(page);
    helpText(page,
             " - VOLO, or NON NE HO PIÙ (I have no more), or PIOMBO. The "
             "card played is my last card of the suit. I can also say BUONA "
             "if it is sure to win.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette in Rome (by Domenico Starna) (5/5)";
    helpText(page,
             " - BUSSO. I have the 3 and at least three low cards, or court "
             "cards, that is at least four cards with the 3, in the suit. I "
             "play a low card and say Busso: some cards of the suit come "
             "out, and I hope to have some sure tricks later. If I have the "
             "3, the ace and low cards I can also say: LA MEGLIO, or BUSSO "
             "LA MEGLIO, I want the best card and the return in the suit.");
    helpText(page,
             " - RIBUSSO. I have the 2 and at least three low cards, or "
             "court cards, of the suit.");
    helpNewLine(page);
    helpText(page,
             "To sum up, if I have 3, 2 and ace of a suit, at the end of "
             "the 1st trick, with the cards still on the table, I can "
             "declare Napoletana in that suit. Other possible good games: "
             "if I have three or four 3s, the same for the 2s and for the "
             "aces.");
    helpText(page,
             "If I am the 1st of a trick and I have these cards of a suit, "
             "together with low cards or court cards of the same suit, I "
             "can say: with 3 and 2, 25; with 3 and ace, LA MEGLIO or BUSSO "
             "LA MEGLIO; with 2 and ace, LA MEGLIO or BUSSO LA MEGLIO; with "
             "3, BUSSO; with 2, RIBUSSO; with ace, 25; with low cards or "
             "court cards, the length of the suit, ALTRE..., VOLO; if I "
             "lack a suit, PIOMBO AD UN PALO.");
    helpText(page,
             "An expert player considers their own top cards (3, 2, ace), "
             "the length of their own suits, the good games, the "
             "declarations, the cards played, and the cards discarded by "
             "the partner and by each opponent.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "About Tressette";
    helpText(page, "Author: Igor Sarzi Sartori");
    helpText(page, "Web: invido.it");
    helpText(page, "Mail: 6colpiunbucosolo (@) gmx.net");
    pages.push_back(page);
}

static void fncBind_GetHelpPagesTressetteITA(void*,
                                             std::vector<HelpPage>& pages) {
    pages.clear();

    HelpPage page;
    page.Title = "Introduzione";
    helpText(page,
             "Il programma è una simulazione del Tressette a quattro "
             "giocatori. Si gioca in coppia: tu e il tuo socio, seduto di "
             "fronte, contro i due avversari ai lati.");
    helpParagraph(page);
    helpText(page, "Gli altri tre giocatori sono guidati dal computer.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Giocare una carta";
    helpText(page,
             "Quando tocca a te, fai click su una carta con il tasto sinistro "
             "del mouse (o toccala) per selezionarla. Poi fai di nuovo click "
             "sulla carta per giocarla, oppure su un pulsante dei segnali per "
             "mandare il segnale e giocare la carta.");
    helpParagraph(page);
    helpText(page,
             "Per giocare subito una carta, usa il tasto destro del mouse o il "
             "doppio click.");
    helpParagraph(page);
    helpText(page,
             "Un suono e i colori invertiti avvertono quando la carta non è "
             "ammessa: bisogna "
             "rispondere al seme della prima carta, se lo si ha in mano.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Uso del programma";
    helpText(page,
             "La piccola figura è accanto al giocatore che deve giocare.");
    helpParagraph(page);
    helpText(page,
             "Il riquadro con il punteggio mostra i punti delle due coppie e "
             "quelli delle ultime giocate.");
    helpParagraph(page);
    helpText(page,
             "Nelle opzioni si possono cambiare i nomi dei giocatori, il "
             "mazzo, i punti della partita, la variante e si possono togliere "
             "le accuse.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Scopo e mazzo";
    helpText(page,
             "Vince la partita la coppia che alla fine di una giocata ha "
             "raggiunto i punti stabiliti (di solito 33) e ne ha più "
             "dell'altra. In caso di parità si gioca un'altra giocata.");
    helpParagraph(page);
    helpText(page, "Si usa un mazzo di 40 carte, 10 per ogni giocatore.");
    helpParagraph(page);
    helpText(page,
             "L'ordine delle carte, dalla più alta alla più bassa, è: 3, 2, "
             "asso, re, cavallo, fante, 7, 6, 5 e 4.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Svolgimento della mano";
    helpText(page,
             "Il primo giocatore gioca una carta qualsiasi. Gli altri, in "
             "senso antiorario, devono giocare una carta dello stesso seme, se "
             "la possiedono.");
    helpParagraph(page);
    helpText(page,
             "Vince la mano chi ha giocato la carta più alta del seme della "
             "prima carta: le altre carte non prendono mai. Chi vince la mano "
             "gioca per primo la mano successiva.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Punti della giocata";
    helpText(page,
             "Ogni asso vale 1 punto. I 3, i 2 e le figure valgono un terzo di "
             "punto: se ne contano tre per fare un punto, gli avanzi si "
             "perdono. Le altre carte non valgono nulla.");
    helpParagraph(page);
    helpText(page,
             "Chi vince l'ultima mano prende un altro punto. Una giocata "
             "assegna in tutto 11 punti.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Accuse";
    helpText(page,
             "Nella prima mano, prima di giocare la carta, si accusano le "
             "combinazioni che si hanno in mano. Il programma lo fa da solo "
             "anche per te.");
    helpNewLine(page);
    helpText(page,
             " - Tre 3, tre 2 o tre assi: 3 punti. Si dice anche il seme che "
             "manca.");
    helpText(page, " - Napoletana (asso, 2 e 3 dello stesso seme): 3 punti.");
    helpText(page, " - Quattro 3, quattro 2 o quattro assi: 4 punti.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Segnali (1/2)";
    helpText(page,
             "Quando una carta è selezionata, i pulsanti mandano un segnale al "
             "socio e giocano la carta. Si può fare in ogni mano, tranne "
             "nell'ultima. I segnali non sono obbligatori.");
    helpNewLine(page);
    helpText(page, " - Busso: gioca la tua carta migliore di questo seme.");
    helpText(page, " - Volo: non ho altre carte di questo seme.");
    helpText(page, " - Striscio: ho ancora molte carte di questo seme.");
    helpText(page, " - Punto: ho ancora una carta di questo seme.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Segnali (2/2)";
    helpText(page, " - Via: lascia perdere questo seme.");
    helpText(page,
             " - Ho il tre, ho il due, ho l'asso: ho questa carta nel seme che "
             "sto giocando.");
    helpParagraph(page);
    helpText(page, "Anche gli avversari sentono i segnali.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Varianti (1/2)";
    helpText(page,
             "La variante si sceglie nelle opzioni e cambia i segnali. I "
             "segnali delle pagine precedenti sono quelli di Breda Cisoni, che "
             "si possono sempre mandare. Nelle altre varianti compaiono solo i "
             "segnali veri per la carta selezionata.");
    helpParagraph(page);
    helpText(page,
             "Neutrale: busso (solo chi gioca per primo nella mano), volo, "
             "liscio (ho una carta più bassa dello stesso seme).");
    helpParagraph(page);
    helpText(page,
             "Chitarrella: segnala solo chi gioca per primo nella mano. Busso, "
             "piombo (non ho altre carte di questo seme), striscio (come "
             "liscio), striscio lungo (ho almeno tre carte di questo seme).");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Varianti (2/2)";
    helpText(page,
             "Romana: segnala solo chi gioca per primo nella mano, e non "
             "ripete lo stesso segnale nello stesso seme.");
    helpNewLine(page);
    helpText(page, " - La meglio: ho l'asso con il 2 o il 3.");
    helpText(page, " - Voglio il 25: ho l'asso, mi servono il 2 e il 3.");
    helpText(page, " - Ho il 25: ho il 2 e il 3.");
    helpText(page, " - Busso: ho il 3. Ribusso: ho il 2.");
    helpText(page,
             " - Volo, un'altra carta, altre due, altre tre, striscio lungo: "
             "quante carte basse mi restano.");
    helpText(page,
             " - Piombo a un palo, a due, a tre: quanti semi mi mancano.");
    helpParagraph(page);
    helpText(page,
             "La partita è ai 41 punti. Se dopo la prima mano una coppia li "
             "raggiunge con le accuse, la partita finisce subito.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Variante Bredese (1/2)";
    helpText(page,
             "La variante bredese è quella del gioco del tressette che si "
             "gioca a Breda Cisoni nel bar della cooperativa o al bar acli. "
             "In questa variante si usano le accuse dei buoni giochi. Per "
             "una perfetta simulazione del gioco è meglio impostare la "
             "lingua sul dialetto bredese per distinguere meglio i segnali.");
    helpNewLine(page);
    helpText(page,
             "I segnali utilizzati vengono normalmente eseguiti con la "
             "mano, e sono, a volte, accompagnati anche da una espressione "
             "vocale. Nel programma essi vengono tutti dichiarati, anche se "
             "nel gioco reale nessun giocatore dice \"ho il tre\", ma dà un "
             "pugno sul tavolo mentre gioca la carta.");
    helpNewLine(page);
    helpText(page,
             "Il giocatore al proprio turno può, giocando una carta, "
             "effettuare un qualsiasi segnale, anche se non corrisponde "
             "alle carte che ha in mano (segnare falso). I segnali non sono "
             "mai obbligatori.");
    helpNewLine(page);
    helpText(page,
             "Di solito il gioco finisce quando una coppia raggiunge il "
             "punteggio di 101 e la coppia perdente passa al banco a pagare "
             "il caffè alla coppia vincitrice, oppure lancia una rivincita "
             "a briscola, ma questo è un altro gioco.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Variante Bredese (2/2)";
    helpText(page, "I segnali utilizzabili nel programma sono:");
    helpNewLine(page);
    helpText(page,
             " - Busso (Cioca): il giocatore butta la carta forte sul "
             "tavolo perché vuole dal compagno la carta migliore.");
    helpText(page,
             " - Volo: il giocatore fa girare la carta in aria e dice "
             "\"volo\". Significa che il giocatore gioca l'ultima carta del "
             "seme della mano.");
    helpText(page,
             " - Striscio lungo: il giocatore striscia la carta sul tavolo. "
             "Significa che egli possiede molte carte del seme della mano.");
    helpText(page,
             " - Punto: il giocatore punta la carta col pollice e dice \"la "
             "punto\", anche per non confondere il segno con l'asso. "
             "Significa che egli possiede ancora una sola carta del seme "
             "della mano.");
    helpText(page,
             " - Via: il giocatore butta via la carta sul tavolo e dice "
             "\"via\". Significa che il socio non deve giocare il seme "
             "\"buttato via\" dal giocatore che ha fatto il segno.");
    helpText(page,
             " - Busso il tre: il giocatore dà un pugno sul tavolo e non "
             "dice nulla. Significa che egli ha il tre nel seme della mano.");
    helpText(page,
             " - Busso il due: il giocatore bussa con le nocche sul tavolo "
             "e non dice nulla. Significa che egli ha il due nel seme della "
             "mano.");
    helpText(page,
             " - Punta l'asso: il giocatore punta la carta col pollice e "
             "non dice nulla. Significa che egli ha l'asso nel seme della "
             "mano.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Variante Neutra (senza patria)";
    helpText(page,
             "Partendo dal presupposto che il tressette è un gioco locale, "
             "diventa difficile definire un insieme di regole del gioco che "
             "vadano bene al nord come al sud dell'Italia. Basta vedere le "
             "regole definite da Wikipedia.it, oppure da Pagat. In realtà "
             "questa variante non dovrebbe neanche esserci, ma visto che "
             "non è possibile implementare tutte le varianti in una volta "
             "sola, meglio averne una che possa permettere di giocare anche "
             "senza localizzazione.");
    helpNewLine(page);
    helpText(page, "Questi sono i segnali supportati:");
    helpNewLine(page);
    helpText(page, " - Busso: invita il compagno a giocare la carta migliore.");
    helpText(page, " - Volo: l'ultima carta del seme della mano.");
    helpText(page,
             " - Liscio: quando il giocatore possiede altre carte basse "
             "dello stesso seme.");
    helpNewLine(page);
    helpText(page,
             "Non è possibile effettuare segnali falsi ed è possibile "
             "segnalare le carte al proprio turno.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Variante Chitarrella (a cura di Domenico Starna)";
    helpText(page,
             "Chitarrella, pseudonimo di un autore sconosciuto, ha scritto "
             "nel 1750 circa un libretto in latino maccheronico, cioè "
             "approssimato e usato in composizioni burlesche: De regulis "
             "Mediatoris, De regulis ludendi ac solvendi in Tresseptem, De "
             "regulis Scoponis. Vi sono le regole del Mediatore (Tressette "
             "in 4 giocatori con il Monte, come nel Terziglio), del "
             "Tressette e dello Scopone, divenute proverbiali.");
    helpText(page,
             "Ha indicato le dichiarazioni ammesse nel Tressette e nel "
             "gioco simile del Mediatore:");
    helpNewLine(page);
    helpText(page,
             " - Busso (Buxo): chiedo al compagno la carta migliore nel "
             "seme e ritorno. Esempi: se ho un ammattatore (Asso, il 2, il "
             "3) con altre tre carte nel seme. Ma per Chitarrella, regola "
             "n. 1, alla prima mano non si bussa con il 3. Dipende dal "
             "complesso delle dieci carte in mano, se si hanno ammattatori "
             "in altri semi per rientrare.");
    helpText(page,
             "Se ho l'Asso, il 2 e il Re oppure altre due carte nel seme.");
    helpText(page,
             "Se ho l'Asso, il 3 e il Re oppure altre due carte nel seme.");
    helpText(page, "Se ho il 2, il 3 e il Re oppure altre due carte nel seme.");
    helpText(page,
             " - Striscio lungo (Striscio prolixo), o Liscio lungo: se ho "
             "molte scartine o figure nel seme, senza ammattatori (Asso, il "
             "2, il 3).");
    helpText(page,
             " - Striscio (Striscio), o Liscio (Liscio): se ho solo due "
             "scartine o figure nel seme.");
    helpText(page,
             " - Piombo (Plumbo): se la carta giocata è l'ultima nel seme.");
    helpNewLine(page);
    helpText(page,
             "Regola n. 29. Numquam ruere in ludendo. Non essere "
             "precipitoso nel gioco, cioè ragiona.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette a Roma (a cura di Domenico Starna) (1/5)";
    helpText(page,
             "Partita a 41 punti con i punti di Accusa, quattro giocatori "
             "in coppia, due contro due. Se dopo 2 partite si ha parità 1 a "
             "1, la bella può essere fatta a 41 oppure a 51 punti. "
             "L'incontro tra le due squadre termina con il punteggio finale "
             "2 a 0 oppure 2 a 1. La seconda partita dell'incontro può "
             "essere fatta con il Tressette oppure con la Briscola a 4 "
             "Raggi, che termina quando una squadra ha vinto 4 smazzate.");
    helpNewLine(page);
    helpText(page, "Accuse, dichiarazioni dei punti di Accusa.");
    helpText(page,
             "Si possono fare entro la fine della 1. mano prima che le 4 "
             "carte vengano prese, alla fine della 1. mano per non "
             "avvantaggiare gli avversari. Si dice ad esempio: Napoletana a "
             "Spade, Tre 3 meno Bastoni, oppure: Tre 3 mancante Bastoni, "
             "oppure: Tre 3 manca Bastoni. Alcuni non dicono il seme "
             "mancante, lo dicono solo a richiesta.");
    helpText(page,
             "Se all'inizio di una smazzata una coppia con i punti di "
             "Accusa raggiunge 41 punti si tira fuori e la partita finisce.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette a Roma (a cura di Domenico Starna) (2/5)";
    helpText(page, "Dichiarazioni, o Segnali.");
    helpText(page,
             "Si possono fare in tutte le prime 9 mani ma solo dal 1. di "
             "ogni mano. Quando si fa una Dichiarazione in un seme, non la "
             "si ripete nelle successive mani dallo stesso giocatore. "
             "All'ultima mano, la 10., sono inutili. I Segnali sono più "
             "numerosi che nella versione classica di Chitarrella. Non sono "
             "obbligatori. I bravi giocatori dicono di giocare non solo con "
             "le proprie 10 carte ma anche con quelle del compagno. Ecco le "
             "principali espressioni, che possono anche variare.");
    helpNewLine(page);
    helpText(page,
             " - LA MEGLIO, oppure LA MIGLIORE, oppure BUSSO LA MEGLIO. "
             "Voglio la carta migliore e ritorno nel seme giocato. Ho "
             "l'Asso, il 2 e almeno due scartine, oppure figure, nel seme, "
             "voglio il 3. Ho l'Asso, il 3 e almeno due scartine, oppure "
             "figure, nel seme, voglio il 2. Gioco la più alta figura o "
             "scartina. Corrisponde a Busso della versione classica di "
             "Chitarrella.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette a Roma (a cura di Domenico Starna) (3/5)";
    helpText(page,
             " - 25, oppure HO L'ASSO. Ho l'Asso e almeno tre scartine, "
             "oppure figure, cioè Asso quarto o più, nel seme, voglio il 2 "
             "e il 3. Gioco la più alta carta, dopo l'Asso, nel seme. 25 "
             "vuol dire il 2 e il 3 dello stesso seme perché nella Primiera "
             "dello Scopone il 2 vale 12 e il 3 vale 13. Oppure ho l'Asso "
             "terzo compreso il Re, esco con il Re e dico 25, quindi prendo "
             "con il Re oppure esce il 2, o il 3.");
    helpNewLine(page);
    helpText(page,
             " - 25, oppure VOGLIO L'ASSO. Ho il 2, il 3 e almeno due "
             "scartine, oppure figure, nel seme. Voglio prendere l'Asso. "
             "Esco con il 3, avendo il 2 e scartine, cerco di prendere "
             "l'Asso. Dire 25 vuol dire chiedere oppure avere il 2 e il 3 "
             "del seme giocato.");
    helpNewLine(page);
    helpText(page,
             " - PIOMBO A UN PALO, oppure VOLO A UN GIOCO. Sono privo di un "
             "palo, seme, che non viene indicato. Lo si può dire anche "
             "insieme ad un'altra dichiarazione. Esempio: LA MEGLIO e "
             "PIOMBO A UN PALO. Se sono privo di due semi, posso dire "
             "PIOMBO A DUE PALI, e analogamente PIOMBO A TRE PALI.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette a Roma (a cura di Domenico Starna) (4/5)";
    helpText(page,
             " - ALTRE DUE CARTE, oppure TERZO LISCIO. Ho altre due "
             "scartine, oppure figure, nel seme oltre la carta giocata. "
             "Posso dire: ALTRE DUE CARTE BUONE, cioè con sicura presa, se "
             "le carte più alte di quel seme sono passate. Analogamente "
             "posso dire: ALTRE TRE CARTE (oppure QUATTRO, CINQUE...). Se "
             "ho almeno altre quattro carte, posso anche dire STRISCIO "
             "LUNGO, oppure LUNGO, senza dire il numero delle scartine. "
             "Posso anche fare l'atto di Striscio con la carta sul tavolo "
             "senza dire il numero di carte.");
    helpNewLine(page);
    helpText(page,
             " - UNA ALTRA CARTA. Ho un'altra scartina o figura nel seme. "
             "Posso anche fare l'atto di un piccolo Striscio con la carta "
             "sul tavolo. Posso dire: ALTRA CARTA BUONA, cioè con sicura "
             "presa, se le carte più alte di quel seme sono passate.");
    helpNewLine(page);
    helpText(page,
             " - VOLO, oppure NON NE HO PIÙ, oppure PIOMBO. La carta "
             "giocata è l'ultima carta nel seme. Posso anche dire BUONA se "
             "è di sicura presa.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Tressette a Roma (a cura di Domenico Starna) (5/5)";
    helpText(page,
             " - BUSSO. Ho il 3 e almeno tre scartine, oppure figure, cioè "
             "ho il 3 almeno quarto, nel seme. Gioco una scartina e dico "
             "Busso, escono alcune carte del seme, sperando di avere "
             "successivamente alcune prese sicure. Se ho il 3, l'Asso e "
             "scartine posso anche dire: LA MEGLIO, oppure BUSSO LA MEGLIO, "
             "voglio la migliore carta e ritorno nel seme.");
    helpText(page,
             " - RIBUSSO. Ho il 2 e almeno tre scartine, oppure figure, nel "
             "seme.");
    helpNewLine(page);
    helpText(page,
             "Ricapitolando, se ho 3, 2 e A in un seme, alla fine della 1. "
             "mano con le carte ancora sul tavolo, posso fare l'Accusa, "
             "dico Napoletana in quel seme. Altre possibili Accuse: se ho "
             "tre oppure quattro 3, lo stesso per i 2, e così per gli A.");
    helpText(page,
             "Se sono 1. di una mano e ho le seguenti carte in un seme "
             "accompagnate da scartine o figure nello stesso seme, posso "
             "dire: se ho 3 e 2, dico 25; se ho 3 e A, dico LA MEGLIO "
             "oppure BUSSO LA MEGLIO; se ho 2 e A, dico LA MEGLIO oppure "
             "BUSSO LA MEGLIO; se ho 3, dico BUSSO; se ho 2, dico RIBUSSO; "
             "se ho A, dico 25; se ho scartine o figure, dico la lunghezza "
             "del palo, seme, ALTRE..., VOLO; se manco di un seme, dico "
             "PIOMBO AD UN PALO.");
    helpText(page,
             "Un giocatore esperto tiene conto dei propri ammattatori (3, "
             "2, A), della lunghezza dei propri pali, delle Accuse, delle "
             "Dichiarazioni, delle carte giocate, delle carte scartate dal "
             "compagno e da ciascuno degli avversari.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Sul Tressette";
    helpText(page, "Autore: Igor Sarzi Sartori");
    helpText(page, "Web: invido.it");
    helpText(page, "Mail: 6colpiunbucosolo (@) gmx.net");
    pages.push_back(page);
}

static LPErrInApp fncBind_Show(void* self) {
    TressetteGfx* pTressetteGfx = (TressetteGfx*)self;
    return pTressetteGfx->Show();
}

static LPErrInApp fncBind_OnResize(void* self, SDL_Surface* pScreen) {
    TressetteGfx* pTressetteGfx = (TressetteGfx*)self;
    return pTressetteGfx->OnResize(pScreen);
}

static void fncBind_SetSceneBackground(void* self,
                                       SDL_Surface* pSceneBackground) {
    TressetteGfx* pTressetteGfx = (TressetteGfx*)self;
    pTressetteGfx->SetSceneBackground(pSceneBackground);
}

static LPErrInApp optionsTressetteHandleEvent(void* self, SDL_Event* pEvent,
                                              const SDL_Point& targetPos) {
    return ((OptionsTressetteGfx*)self)->HandleEvent(pEvent, targetPos);
}

static LPErrInApp optionsTressetteHandleIterate(void* self, bool& done) {
    return ((OptionsTressetteGfx*)self)->HandleIterate(done);
}

static bool optionsTressetteIsOngoing(void* self) {
    return ((OptionsTressetteGfx*)self)->IsOngoing();
}

static LPErrInApp optionsTressetteInitialize(void* self, SDL_Surface* pScreen,
                                             UpdateScreenCb& fnUpdateScreen,
                                             OptionDelegator& optDlg,
                                             SDL_Window* pWindow) {
    return ((OptionsTressetteGfx*)self)
        ->Initialize(pScreen, fnUpdateScreen, optDlg, pWindow);
}

static LPErrInApp optionsTressetteShow(void* self,
                                       SDL_Surface* pSceneBackground,
                                       std::string& caption) {
    return ((OptionsTressetteGfx*)self)->Show(pSceneBackground, caption);
}

static void optionsTressetteReset(void* self) {
    ((OptionsTressetteGfx*)self)->Reset();
}

static LPErrInApp optionsTressetteUpdateScreen(void* self, SDL_Surface* pScreen,
                                               SDL_Surface* pSceneBackground) {
    return ((OptionsTressetteGfx*)self)
        ->UpdateScreen(pScreen, pSceneBackground);
}

OptionsGfxCb GameSelectorTressette::PrepOptionsGfx() {
    delete (OptionsTressetteGfx*)_p_OptionsGfx;
    _p_OptionsGfx = new OptionsTressetteGfx();

    static VOptionsGfxCb const tc = {
        .HandleEvent = (&optionsTressetteHandleEvent),
        .HandleIterate = (&optionsTressetteHandleIterate),
        .IsOngoing = (&optionsTressetteIsOngoing),
        .Initialize = (&optionsTressetteInitialize),
        .Show = (&optionsTressetteShow),
        .Reset = (&optionsTressetteReset),
        .UpdateScreen = (&optionsTressetteUpdateScreen)};
    return (OptionsGfxCb){.tc = &tc, .self = _p_OptionsGfx};
}

static LPErrInApp highScoreTressetteLoad(void* self) {
    return ((HighScoreTressetteGfx*)self)->Load();
}

static LPErrInApp highScoreTressetteHandleEvent(void* self, SDL_Event* pEvent) {
    return ((HighScoreTressetteGfx*)self)->HandleEvent(pEvent);
}

static LPErrInApp highScoreTressetteHandleIterate(void* self, bool& done) {
    return ((HighScoreTressetteGfx*)self)->HandleIterate(done);
}

static bool highScoreTressetteIsOngoing(void* self) {
    return ((HighScoreTressetteGfx*)self)->IsOngoing();
}

static void highScoreTressetteReset(void* self) {
    ((HighScoreTressetteGfx*)self)->Reset();
}

static LPErrInApp highScoreTressetteShow(void* self, SDL_Surface* pScreen,
                                         SDL_Surface* pSurfTitle,
                                         UpdateScreenCb& fnUpdateScreen) {
    return ((HighScoreTressetteGfx*)self)
        ->Show(pScreen, pSurfTitle, fnUpdateScreen);
}

static void highScoreTressetteUpdateScreen(void* self, SDL_Surface* pScreen) {
    ((HighScoreTressetteGfx*)self)->UpdateScreen(pScreen);
}

static LPErrInApp creditsTressetteHandleEvent(void* self, SDL_Event* pEvent) {
    return ((CreditsTressetteView*)self)->HandleEvent(pEvent);
}

static LPErrInApp creditsTressetteHandleIterate(void* self, bool& done) {
    return ((CreditsTressetteView*)self)->HandleIterate(done);
}

static bool creditsTressetteIsOngoing(void* self) {
    return ((CreditsTressetteView*)self)->IsOngoing();
}

static void creditsTressetteReset(void* self) {
    ((CreditsTressetteView*)self)->Reset();
}

static void creditsTressetteShow(void* self, SDL_Surface* pScreen,
                                 SDL_Surface* pSurfTitle,
                                 UpdateScreenCb& fnUpdateScreen) {
    ((CreditsTressetteView*)self)->Show(pScreen, pSurfTitle, fnUpdateScreen);
}

static void creditsTressetteUpdateScreen(void* self, SDL_Surface* pScreen) {
    ((CreditsTressetteView*)self)->UpdateScreen(pScreen);
}

CreditsGfxCb GameSelectorTressette::PrepCreditsGfx() {
    if (_p_CreditsGfx == NULL) {
        _p_CreditsGfx = new CreditsTressetteView();
    }
    static VCreditsGfxCb const tc = {
        .HandleEvent = (&creditsTressetteHandleEvent),
        .HandleIterate = (&creditsTressetteHandleIterate),
        .IsOngoing = (&creditsTressetteIsOngoing),
        .Reset = (&creditsTressetteReset),
        .Show = (&creditsTressetteShow),
        .UpdateScreen = (&creditsTressetteUpdateScreen)};
    return (CreditsGfxCb){.tc = &tc, .self = _p_CreditsGfx};
}

HighScoreGfxCb GameSelectorTressette::PrepHighScoreGfx() {
    if (_p_HighScoreGfx == NULL) {
        _p_HighScoreGfx = new HighScoreTressetteGfx();
    }
    static VHighScoreGfxCb const tc = {
        .Load = (&highScoreTressetteLoad),
        .HandleEvent = (&highScoreTressetteHandleEvent),
        .HandleIterate = (&highScoreTressetteHandleIterate),
        .IsOngoing = (&highScoreTressetteIsOngoing),
        .Reset = (&highScoreTressetteReset),
        .Show = (&highScoreTressetteShow),
        .UpdateScreen = (&highScoreTressetteUpdateScreen)};
    return (HighScoreGfxCb){.tc = &tc, .self = _p_HighScoreGfx};
}

GameGfxCb GameSelectorTressette::PrepGameGfx() {
    if (_p_Gfx != NULL) {
        delete (TressetteGfx*)_p_Gfx;
    }
    _p_Gfx = new TressetteGfx();
    ((TressetteGfx*)_p_Gfx)
        ->SetHighScore((HighScoreTressetteGfx*)_p_HighScoreGfx);
    static VGameGfxCb const tc = {
        .HandleEvent = (&fncBind_HandleEvent),
        .HandleIterate = (&fncBind_HandleIterate),
        .Initialize = (&fncBind_Initialize),
        .SetSceneBackground = (&fncBind_SetSceneBackground),
        .Show = (&fncBind_Show),
        .OnResize = (&fncBind_OnResize)};
    return (GameGfxCb){.tc = &tc, .self = _p_Gfx};
}

GameHelpPagesCb GameSelectorTressette::PrepareGameHelpPages() {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    if (pGameSettings->CurrentLanguage == Languages::eLangId::LANG_ENG) {
        static VGameHelpPagesCb const tc = {
            .GetHelpPages = (&fncBind_GetHelpPagesTressetteENG)};
        return (GameHelpPagesCb){.tc = &tc, .self = this};
    } else {
        static VGameHelpPagesCb const tc = {
            .GetHelpPages = (&fncBind_GetHelpPagesTressetteITA)};
        return (GameHelpPagesCb){.tc = &tc, .self = this};
    }
}

static void registerTressetteMusicFiles(void*, MusicManager* pMusicManager) {
    pMusicManager->AddSoundFileName(MusicManager::MUSIC_INIT_SND, DATA_PREFIX
                                    "tressette/music/mand_intro.ogg");
    pMusicManager->AddSoundFileName(MusicManager::MUSIC_CREDITS_SND,
                                    DATA_PREFIX "music/watermusic.ogg");
    pMusicManager->AddWavFileName(MusicManager::EFFECT_OVER,
                                  DATA_PREFIX "music/click_over.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_EFC_CLICK, DATA_PREFIX
                                  "tressette/music/effects/click_4bit.wav");
    pMusicManager->AddWavFileName(MusicManager::SND_EFC_CARDFALSE,
                                  DATA_PREFIX "tressette/music/effects/ba.wav");
}

MusicManagerCb GameSelectorTressette::PrepareMusicManager() {
    static VMusicManagerCb const tc = {.RegisterFiles =
                                           (&registerTressetteMusicFiles)};
    return (MusicManagerCb){.tc = &tc, .self = this};
}

enum Languages::eStringID GameSelectorTressette::GetGameTitle() {
    return Languages::ID_TRESSETTE;
}

const char* GameSelectorTressette::GetTitleImageFile() const {
    return DATA_PREFIX "tressette/images/titlecredits.png";
}

const char* GameSelectorTressette::GetSceneBackgroundFile(
    SceneBackgroundContext context) const {
    switch (context) {
        case SceneBackgroundContext::MainScreen:
            return DATA_PREFIX "tressette/images/febbraio14.jpg";
        case SceneBackgroundContext::GameScreen:
            return DATA_PREFIX "tressette/images/im000740.jpg";
        case SceneBackgroundContext::OptionsScreen:
            return DATA_PREFIX "tressette/images/tavolino.jpg";
    }
    return NULL;
}

void GameSelectorTressette::InitializeGameSettings() {
    TressetteSettings::SetDefaults();
}

void GameSelectorTressette::ApplyLoadedSettings() {
    TressetteSettings::Validate();
}

GameSelector* CreateGameSelector() { return new GameSelectorTressette(); }
