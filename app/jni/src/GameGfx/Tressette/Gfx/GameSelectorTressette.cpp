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
