#include "GameSelector.h"

#include "GameSelector.h"

class GameSelectorSolitario final : public GameSelector {
   public:
    GameSelectorSolitario();
    ~GameSelectorSolitario() override;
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
#include "GameGfx/Solitario/SolitarioGfx.h"
#include "GameSettings.h"
#include "MusicManager.h"
#include "CreditsSolitarioView.h"
#include "HighScoreSolitarioGfx.h"
#include "OptionsSolitarioGfx.h"

GameSelectorSolitario::GameSelectorSolitario() {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    pGameSettings->SetGameTypeGfx(GameTypeEnum::Solitario, "Solitario");
    _p_Gfx = NULL;
    _p_OptionsGfx = NULL;
    _p_HighScoreGfx = NULL;
    _p_CreditsGfx = NULL;
}

GameSelectorSolitario::~GameSelectorSolitario() {
    delete (SolitarioGfx*)_p_Gfx;
    delete (OptionsSolitarioGfx*)_p_OptionsGfx;
    delete (HighScoreSolitarioGfx*)_p_HighScoreGfx;
    delete (CreditsSolitarioView*)_p_CreditsGfx;
}

LPErrInApp fncBind_HandleEvent(void* self, SDL_Event* pEvent,
                               const SDL_Point& targetPos) {
    SolitarioGfx* pSolitarioGfx = (SolitarioGfx*)self;
    return pSolitarioGfx->HandleEvent(pEvent, targetPos);
}

LPErrInApp fncBind_HandleIterate(void* self, bool& done) {
    SolitarioGfx* pSolitarioGfx = (SolitarioGfx*)self;
    return pSolitarioGfx->HandleIterate(done);
}

LPErrInApp fncBind_Initialize(void* self, SDL_Surface* pScreen,
                              UpdateScreenCb& fnUpdateScreen,
                              SDL_Window* pWindow,
                              SDL_Surface* pSceneBackground) {
    SolitarioGfx* pSolitarioGfx = (SolitarioGfx*)self;
    return pSolitarioGfx->Initialize(pScreen, fnUpdateScreen, pWindow,
                                     pSceneBackground);
}

void fncBind_GetHelpPagesSolitarioENG(void* self,
                                      std::vector<HelpPage>& pages) {
    TRACE_DEBUG("[fncBind_GetHelpPages] build pages for Solitario ENG\n");
    pages.clear();

    HelpPage page1;
    page1.Title = "Welcome to Solitario";
    page1.Items.push_back(
        {HelpItemType::TEXT,
         "This collection of solitaire games is designed to bring you hours of "
         "fun and challenge using traditional Italian card decks.",
         ""});
    page1.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page1.Items.push_back({HelpItemType::TEXT,
                           "Use the mouse or touch screen to move cards. Drag "
                           "and drop is fully supported.",
                           ""});
    page1.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page1.Items.push_back({HelpItemType::IMAGE, "", "solitario/images/sol_ingame.png"});
    page1.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page1.Items.push_back({HelpItemType::TEXT,
                           "The game supports multiple regional decks like "
                           "Piacentine, Napoletane, and more.",
                           ""});
    pages.push_back(page1);

    HelpPage page2;
    page2.Title = "Game Rules";
    page2.Items.push_back(
        {HelpItemType::TEXT,
         "Objective: build up four foundations from Ace to King in each suit.",
         ""});
    page2.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page2.Items.push_back({HelpItemType::TEXT,
                           "Tableau piles can be built down by alternating "
                           "colors. Empty spots can be filled with a King.",
                           ""});
    page2.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page2.Items.push_back(
        {HelpItemType::IMAGE, "", "solitario/images/sol_basamento.png"});
    pages.push_back(page2);

    HelpPage page3;
    page3.Title = "Controls";
    page3.Items.push_back({HelpItemType::TEXT,
                           "Double click on a card to automatically move it to "
                           "a foundation if valid.",
                           ""});
    page3.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page3.Items.push_back({HelpItemType::TEXT,
                           "Press 'Options' in the main menu to change "
                           "settings like background and language.",
                           ""});
    pages.push_back(page3);

    // Page 4: Tarocco Piemontese (Intro)
    HelpPage page4;
    page4.Title = "Tarocco Piemontese";
    page4.Items.push_back({HelpItemType::TEXT,
                           "Among the various decks supported, there is the "
                           "splendid Tarocco Piemontese.",
                           ""});
    page4.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page4.Items.push_back({HelpItemType::TEXT,
                           "It is a deck of 78 cards (56 suited and 22 "
                           "Triumphs). In this game, it allows for higher "
                           "scores than the standard 40-card deck.",
                           ""});
    page4.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page4.Items.push_back({HelpItemType::IMAGE, "", "solitario/images/sol_tarocco.png"});
    pages.push_back(page4);

    // Page 5: Suits and Deck
    HelpPage page5;
    page5.Title = "Suits and Deck";
    page5.Items.push_back({HelpItemType::TEXT, "Suits translation:", ""});
    page5.Items.push_back(
        {HelpItemType::TEXT, " - Spade: Swords (Spades)", ""});
    page5.Items.push_back({HelpItemType::TEXT, " - Coppe: Cups (Hearts)", ""});
    page5.Items.push_back(
        {HelpItemType::TEXT, " - Denari: Coins (Diamonds)", ""});
    page5.Items.push_back(
        {HelpItemType::TEXT, " - Bastoni: Batons (Clubs)", ""});
    page5.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page5.Items.push_back(
        {HelpItemType::TEXT,
         "In the modern French Tarot, suited cards are Piques, "
         "Coeurs, Carreaux, and Trèfles.",
         ""});
    pages.push_back(page5);

    // Page 6: Terminology and Mottos
    HelpPage page6;
    page6.Title = "Terminology and Mottos";
    page6.Items.push_back({HelpItemType::TEXT,
                           "The Aces feature Latin mottos such as 'Carpe diem' "
                           "and 'Gutta cavat lapidem'.",
                           ""});
    page6.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page6.Items.push_back({HelpItemType::TEXT,
                           "Chitarrella, an 18th-century author, described "
                           "the suits as: Mucro, cuppa, nummus, and baculus.",
                           ""});
    pages.push_back(page6);

    // Page 7: Deck Details
    HelpPage page7;
    page7.Title = "Deck Details";
    page7.Items.push_back(
        {HelpItemType::TEXT,
         "The Fool (numbered 0) is shown catching a butterfly.", ""});
    page7.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page7.Items.push_back({HelpItemType::TEXT,
                           "The Devil (Triumph 15) features ironic pulling "
                           "faces with their tongues out.",
                           ""});
    page7.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page7.Items.push_back({HelpItemType::TEXT,
                           "Swords are often curved like sabres, while "
                           "Batons are straight like maces.",
                           ""});
    pages.push_back(page7);

    // Page 8: History and Meanings
    HelpPage page8;
    page8.Title = "History and Meanings";
    page8.Items.push_back({HelpItemType::TEXT,
                           "In the 15th Century, it was called Ludus "
                           "Triumphorum (Game of Triumphs).",
                           ""});
    page8.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page8.Items.push_back({HelpItemType::TEXT,
                           "The word 'Trump' (Trumpf) comes from the Italian "
                           "'Trionfi'. 'Tarot' comes from 'Tarocco'.",
                           ""});
    page8.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page8.Items.push_back({HelpItemType::TEXT,
                           "The first Triumph is 'Il Bagatto', representing "
                           "a magician or conjurer.",
                           ""});
    pages.push_back(page8);

    // Page 9: Triumphs (2-13)
    HelpPage page9;
    page9.Title = "Triumphs (Civil & Life)";
    page9.Items.push_back(
        {HelpItemType::TEXT, "2: The Empress | 3: The Emperor", ""});
    page9.Items.push_back(
        {HelpItemType::TEXT, "4: The Popess  | 5: The Pope", ""});
    page9.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page9.Items.push_back({HelpItemType::TEXT, "6: Temperance  | 7: Love", ""});
    page9.Items.push_back(
        {HelpItemType::TEXT, "8: The Chariot | 9: Strength", ""});
    page9.Items.push_back(
        {HelpItemType::TEXT, "10: Fortune    | 11: Time", ""});
    page9.Items.push_back(
        {HelpItemType::TEXT, "12: The Hanged | 13: Death", ""});
    pages.push_back(page9);

    // Page 10: Triumphs (Afterlife)
    HelpPage page10;
    page10.Title = "Triumphs (Afterlife)";
    page10.Items.push_back(
        {HelpItemType::TEXT, "14: The Devil  | 15: Lightning", ""});
    page10.Items.push_back(
        {HelpItemType::TEXT, "16: The Star   | 17: The Moon", ""});
    page10.Items.push_back(
        {HelpItemType::TEXT, "18: The Sun    | 19: Judgement", ""});
    page10.Items.push_back(
        {HelpItemType::TEXT, "20: Justice    | 21: The World", ""});
    page10.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page10.Items.push_back({HelpItemType::TEXT, "22/0: The Fool (Matto)", ""});
    pages.push_back(page10);

    // Page 11: Game Rules (4 players)
    HelpPage page11;
    page11.Title = "Game Rules (Multiplayer)";
    page11.Items.push_back({HelpItemType::TEXT,
                            "Traditionally played by 4 players in teams "
                            "(2 against 2).",
                            ""});
    page11.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page11.Items.push_back({HelpItemType::TEXT,
                            "The dealer gives 19 cards each and discards 2 "
                            "(excluding Kings and Triumphs).",
                            ""});
    page11.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page11.Items.push_back({HelpItemType::TEXT,
                            "The session usually consists of 12 games, so "
                            "everyone plays together once.",
                            ""});
    pages.push_back(page11);

    // Page 12: Suit Ranking
    HelpPage page12;
    page12.Title = "Suit Ranking";
    page12.Items.push_back(
        {HelpItemType::TEXT, "Long Suits (Swords/Batons):", ""});
    page12.Items.push_back(
        {HelpItemType::TEXT, "K, Q, C, J, 10, 9, 8... to Ace.", ""});
    page12.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page12.Items.push_back(
        {HelpItemType::TEXT, "Short Suits (Coins/Cups):", ""});
    page12.Items.push_back(
        {HelpItemType::TEXT, "K, Q, C, J, Ace, 2, 3... up to 10.", ""});
    page12.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page12.Items.push_back({HelpItemType::TEXT,
                            "Note: backwards ranking for numeral cards "
                            "in short suits!",
                            ""});
    pages.push_back(page12);

    // Page 13: Scoring (Tricks)
    HelpPage page13;
    page13.Title = "Scoring (Tricks)";
    page13.Items.push_back({HelpItemType::TEXT,
                            "1 point per trick. Bonus points for honors:", ""});
    page13.Items.push_back(
        {HelpItemType::TEXT, " - King/Matto/20/1: 4 points", ""});
    page13.Items.push_back({HelpItemType::TEXT, " - Queen: 3 points", ""});
    page13.Items.push_back({HelpItemType::TEXT, " - Cavallo: 2 points", ""});
    page13.Items.push_back({HelpItemType::TEXT, " - Jack: 1 point", ""});
    pages.push_back(page13);

    // Page 14: Final Scoring
    HelpPage page14;
    page14.Title = "Final Scoring";
    page14.Items.push_back({HelpItemType::TEXT,
                            "The total points in a game are 72. Average "
                            "for a team is 36 points.",
                            ""});
    page14.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page14.Items.push_back({HelpItemType::TEXT,
                            "The Lightning has become the Tower, and Time "
                            "has become the Hermit in newer decks.",
                            ""});
    pages.push_back(page14);
}

void fncBind_GetHelpPagesSolitarioITA(void* self,
                                      std::vector<HelpPage>& pages) {
    TRACE_DEBUG("[fncBind_GetHelpPages] build pages for Solitario ITA\n");
    pages.clear();

    // Page 1: Benvenuto & Layout
    HelpPage page1;
    page1.Title = "Benvenuto in Solitario";
    page1.Items.push_back(
        {HelpItemType::TEXT,
         "Questo è il classico gioco del Solitario con le carte da Briscola.",
         ""});
    page1.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page1.Items.push_back({HelpItemType::TEXT,
                           "Il tavolo di gioco si suddivide in tre sezioni: il "
                           "basamento degli Assi, le pile di carte e il mazzo "
                           "delle carte restanti.",
                           ""});
    page1.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page1.Items.push_back({HelpItemType::IMAGE, "", "solitario/images/sol_ingame.png"});
#if HASFULLSCREENBUTTON
    page1.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page1.Items.push_back(
        {HelpItemType::TEXT,
         "Durante la partita, è possibile avere la modalità "
         "Full Screen (tasto F oppure il pulsante in basso a destra)."});
#endif
    pages.push_back(page1);

    // Page 2: Comandi
    HelpPage page2;
    page2.Title = "Comandi di gioco";
    page2.Items.push_back({HelpItemType::TEXT,
                           "Il Solitario si gioca con il mouse o con il touch "
                           "screen. Con la tastiera è possibile:",
                           ""});
    page2.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page2.Items.push_back(
        {HelpItemType::TEXT, "- Iniziare una nuova partita (tasto N)", ""});
    page2.Items.push_back(
        {HelpItemType::TEXT, "- Uscire dal gioco (tasto Escape)", ""});
    page2.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page2.Items.push_back({HelpItemType::TEXT,
                           "Il tasto destro (o doppio tap) invia "
                           "automaticamente una carta sul basamento.",
                           ""});
    pages.push_back(page2);

    // Page 3: Scopo del gioco
    HelpPage page3;
    page3.Title = "Scopo del gioco";
    page3.Items.push_back({HelpItemType::TEXT,
                           "Il gioco termina quando le quattro pile in alto a "
                           "destra contengono tutte le carte ordinate per "
                           "seme, dall'Asso fino al Re.",
                           ""});
    page3.Items.push_back({HelpItemType::NEW_LINE, "", ""});
    page3.Items.push_back({HelpItemType::IMAGE, "", "solitario/images/sol_fine.png"});
    pages.push_back(page3);

    // Page 4: Movimenti (Colore)
    HelpPage page4;
    page4.Title = "Movimenti (Colore)";
    page4.Items.push_back({HelpItemType::TEXT,
                           "Una carta può essere spostata sopra un'altra di "
                           "un'altra pila se i semi sono di colore diverso.",
                           ""});
    page4.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page4.Items.push_back({HelpItemType::TEXT,
                           "Spade e Bastoni sono semi NERI, mentre Coppe e "
                           "Denari sono semi ROSSI.",
                           ""});
    page4.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page4.Items.push_back({HelpItemType::TEXT,
                           "Un seme rosso va messo sopra un seme nero e "
                           "viceversa (alternanza di colore).",
                           ""});
    pages.push_back(page4);

    // Page 5: Movimenti (Rango & Tarocco)
    HelpPage page5;
    page5.Title = "Movimenti (Rango)";
    page5.Items.push_back({HelpItemType::TEXT,
                           "L'ordine deve essere decrescente. Esempio: sotto "
                           "un Fante ci va un Sette, sotto un Re un Cavallo.",
                           ""});
    page5.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page5.Items.push_back({HelpItemType::TEXT,
                           "Col mazzo del Tarocco, l'ordine è: Re, Donna, "
                           "Cavallo, Fante, Dieci... fino all'Asso.",
                           ""});
    page5.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page5.Items.push_back({HelpItemType::TEXT,
                           "Solo un Re può essere spostato in uno spazio vuoto "
                           "sul basamento delle pile.",
                           ""});
    pages.push_back(page5);

    // Page 6: Basamento & Mazzo
    HelpPage page6;
    page6.Title = "Basamento e Mazzo";
    page6.Items.push_back({HelpItemType::TEXT,
                           "Quando scopri un Asso, mettilo nel basamento in "
                           "alto a destra. Poi prosegui con Due, Tre...",
                           ""});
    page6.Items.push_back(
        {HelpItemType::IMAGE, "", "solitario/images/sol_basamento.png"});
    page6.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page6.Items.push_back({HelpItemType::TEXT,
                           "Se sei bloccato, usa il mazzo di supporto. Usalo "
                           "con cautela: il punteggio cala ad ogni giro!",
                           ""});
    page6.Items.push_back({HelpItemType::IMAGE, "", "solitario/images/sol_mazzo.png"});
    pages.push_back(page6);

    // Page 7: Punteggio
    HelpPage page7;
    page7.Title = "Punteggio";
    page7.Items.push_back({HelpItemType::TEXT, "Punteggio Virtuoso:", ""});
    page7.Items.push_back({HelpItemType::TEXT, " - Carta sul tavolo: +45", ""});
    page7.Items.push_back({HelpItemType::TEXT, " - Carta girata: +25", ""});
    page7.Items.push_back(
        {HelpItemType::TEXT, " - Carta su base assi: +60", ""});
    page7.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page7.Items.push_back({HelpItemType::TEXT, "Penalità:", ""});
    page7.Items.push_back({HelpItemType::TEXT, " - Ogni secondo: -1", ""});
    page7.Items.push_back(
        {HelpItemType::TEXT, " - Dalla base al tavolo: -75", ""});
    page7.Items.push_back({HelpItemType::TEXT, " - Mazzo rigirato: -175", ""});
    pages.push_back(page7);

    // Page 8: Bonus finale
    HelpPage page8;
    page8.Title = "Bonus Finale";
    page8.Items.push_back(
        {HelpItemType::TEXT, "Se vinci, ricevi un bonus calcolato come:", ""});
    page8.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page8.Items.push_back(
        {HelpItemType::TEXT, "Bonus = 2 * Punti - (10 * Secondi)", ""});
    page8.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
    page8.Items.push_back(
        {HelpItemType::TEXT, "Il punteggio finale sarà: Bonus + Punti", ""});
    pages.push_back(page8);
}

LPErrInApp fncBind_Show(void* self) {
    SolitarioGfx* pSolitarioGfx = (SolitarioGfx*)self;
    return pSolitarioGfx->Show();
}

LPErrInApp fncBind_OnResize(void* self, SDL_Surface* pScreen) {
    SolitarioGfx* pSolitarioGfx = (SolitarioGfx*)self;
    return pSolitarioGfx->OnResize(pScreen);
}

static LPErrInApp optionsSolitarioHandleEvent(void* self, SDL_Event* pEvent,
                                              const SDL_Point& targetPos) {
    return ((OptionsSolitarioGfx*)self)->HandleEvent(pEvent, targetPos);
}

static LPErrInApp optionsSolitarioHandleIterate(void* self, bool& done) {
    return ((OptionsSolitarioGfx*)self)->HandleIterate(done);
}

static bool optionsSolitarioIsOngoing(void* self) {
    return ((OptionsSolitarioGfx*)self)->IsOngoing();
}

static LPErrInApp optionsSolitarioInitialize(void* self, SDL_Surface* pScreen,
                                             UpdateScreenCb& fnUpdateScreen,
                                             OptionDelegator& optDlg,
                                             SDL_Window* pWindow) {
    return ((OptionsSolitarioGfx*)self)
        ->Initialize(pScreen, fnUpdateScreen, optDlg, pWindow);
}

static LPErrInApp optionsSolitarioShow(void* self,
                                       SDL_Surface* pSceneBackground,
                                       std::string& caption) {
    return ((OptionsSolitarioGfx*)self)->Show(pSceneBackground, caption);
}

static void optionsSolitarioReset(void* self) {
    ((OptionsSolitarioGfx*)self)->Reset();
}

static LPErrInApp optionsSolitarioUpdateScreen(void* self, SDL_Surface* pScreen,
                                               SDL_Surface* pSceneBackground) {
    return ((OptionsSolitarioGfx*)self)
        ->UpdateScreen(pScreen, pSceneBackground);
}

static LPErrInApp highScoreSolitarioLoad(void* self) {
    return ((HighScoreSolitarioGfx*)self)->Load();
}

static LPErrInApp highScoreSolitarioHandleEvent(void* self, SDL_Event* pEvent) {
    return ((HighScoreSolitarioGfx*)self)->HandleEvent(pEvent);
}

static LPErrInApp highScoreSolitarioHandleIterate(void* self, bool& done) {
    return ((HighScoreSolitarioGfx*)self)->HandleIterate(done);
}

static bool highScoreSolitarioIsOngoing(void* self) {
    return ((HighScoreSolitarioGfx*)self)->IsOngoing();
}

static void highScoreSolitarioReset(void* self) {
    ((HighScoreSolitarioGfx*)self)->Reset();
}

static LPErrInApp highScoreSolitarioShow(void* self, SDL_Surface* pScreen,
                                         SDL_Surface* pSurfTitle,
                                         UpdateScreenCb& fnUpdateScreen) {
    return ((HighScoreSolitarioGfx*)self)
        ->Show(pScreen, pSurfTitle, fnUpdateScreen);
}

static void highScoreSolitarioUpdateScreen(void* self, SDL_Surface* pScreen) {
    ((HighScoreSolitarioGfx*)self)->UpdateScreen(pScreen);
}

static LPErrInApp creditsSolitarioHandleEvent(void* self, SDL_Event* pEvent) {
    return ((CreditsSolitarioView*)self)->HandleEvent(pEvent);
}

static LPErrInApp creditsSolitarioHandleIterate(void* self, bool& done) {
    return ((CreditsSolitarioView*)self)->HandleIterate(done);
}

static bool creditsSolitarioIsOngoing(void* self) {
    return ((CreditsSolitarioView*)self)->IsOngoing();
}

static void creditsSolitarioReset(void* self) {
    ((CreditsSolitarioView*)self)->Reset();
}

static void creditsSolitarioShow(void* self, SDL_Surface* pScreen,
                                 SDL_Surface* pSurfTitle,
                                 UpdateScreenCb& fnUpdateScreen) {
    ((CreditsSolitarioView*)self)->Show(pScreen, pSurfTitle, fnUpdateScreen);
}

static void creditsSolitarioUpdateScreen(void* self, SDL_Surface* pScreen) {
    ((CreditsSolitarioView*)self)->UpdateScreen(pScreen);
}

CreditsGfxCb GameSelectorSolitario::PrepCreditsGfx() {
    if (_p_CreditsGfx == NULL) {
        _p_CreditsGfx = new CreditsSolitarioView();
    }
    static VCreditsGfxCb const tc = {
        .HandleEvent = (&creditsSolitarioHandleEvent),
        .HandleIterate = (&creditsSolitarioHandleIterate),
        .IsOngoing = (&creditsSolitarioIsOngoing),
        .Reset = (&creditsSolitarioReset),
        .Show = (&creditsSolitarioShow),
        .UpdateScreen = (&creditsSolitarioUpdateScreen)};
    return (CreditsGfxCb){.tc = &tc, .self = _p_CreditsGfx};
}

OptionsGfxCb GameSelectorSolitario::PrepOptionsGfx() {
    delete (OptionsSolitarioGfx*)_p_OptionsGfx;
    _p_OptionsGfx = new OptionsSolitarioGfx();

    static VOptionsGfxCb const tc = {
        .HandleEvent = (&optionsSolitarioHandleEvent),
        .HandleIterate = (&optionsSolitarioHandleIterate),
        .IsOngoing = (&optionsSolitarioIsOngoing),
        .Initialize = (&optionsSolitarioInitialize),
        .Show = (&optionsSolitarioShow),
        .Reset = (&optionsSolitarioReset),
        .UpdateScreen = (&optionsSolitarioUpdateScreen)};
    return (OptionsGfxCb){.tc = &tc, .self = _p_OptionsGfx};
}

HighScoreGfxCb GameSelectorSolitario::PrepHighScoreGfx() {
    if (_p_HighScoreGfx == NULL) {
        _p_HighScoreGfx = new HighScoreSolitarioGfx();
    }
    static VHighScoreGfxCb const tc = {
        .Load = (&highScoreSolitarioLoad),
        .HandleEvent = (&highScoreSolitarioHandleEvent),
        .HandleIterate = (&highScoreSolitarioHandleIterate),
        .IsOngoing = (&highScoreSolitarioIsOngoing),
        .Reset = (&highScoreSolitarioReset),
        .Show = (&highScoreSolitarioShow),
        .UpdateScreen = (&highScoreSolitarioUpdateScreen)};
    return (HighScoreGfxCb){.tc = &tc, .self = _p_HighScoreGfx};
}

GameGfxCb GameSelectorSolitario::PrepGameGfx() {
    if (_p_Gfx != NULL) {
        delete (SolitarioGfx*)_p_Gfx;
    }
    _p_Gfx = new SolitarioGfx();
    ((SolitarioGfx*)_p_Gfx)
        ->SetHighScore((HighScoreSolitarioGfx*)_p_HighScoreGfx);
    static VGameGfxCb const tc = {.HandleEvent = (&fncBind_HandleEvent),
                                  .HandleIterate = (&fncBind_HandleIterate),
                                  .Initialize = (&fncBind_Initialize),
                                  .Show = (&fncBind_Show),
                                  .OnResize = (&fncBind_OnResize)};
    return (GameGfxCb){.tc = &tc, .self = _p_Gfx};
}

GameHelpPagesCb GameSelectorSolitario::PrepareGameHelpPages() {
    GameSettings* pGameSettings = GameSettings::GetSettings();
    if (pGameSettings->CurrentLanguage == Languages::eLangId::LANG_ENG) {
        static VGameHelpPagesCb const tc = {
            .GetHelpPages = (&fncBind_GetHelpPagesSolitarioENG)};
        return (GameHelpPagesCb){.tc = &tc, .self = this};
    } else {
        static VGameHelpPagesCb const tc = {
            .GetHelpPages = (&fncBind_GetHelpPagesSolitarioITA)};
        return (GameHelpPagesCb){.tc = &tc, .self = this};
    }
}

static void registerSolitarioMusicFiles(void*, MusicManager* pMusicManager) {
    pMusicManager->AddSoundFileName(
        MusicManager::MUSIC_INIT_SND,
        DATA_PREFIX "solitario/music/wolmer-invido.ogg");
    pMusicManager->AddSoundFileName(
        MusicManager::MUSIC_CREDITS_SND, DATA_PREFIX "music/watermusic.ogg");
    pMusicManager->AddSoundFileName(
        MusicManager::MUSIC_PLAY_SND,
        DATA_PREFIX "solitario/music/wings-of-the-wind.ogg");
    pMusicManager->AddWavFileName(MusicManager::EFFECT_OVER,
                                  DATA_PREFIX "music/click_over.wav");
}

MusicManagerCb GameSelectorSolitario::PrepareMusicManager() {
    static VMusicManagerCb const tc = {
        .RegisterFiles = (&registerSolitarioMusicFiles)};
    return (MusicManagerCb){.tc = &tc, .self = this};
}

enum Languages::eStringID GameSelectorSolitario::GetGameTitle() {
    return Languages::ID_SOLITARIO;
}

const char* GameSelectorSolitario::GetTitleImageFile() const {
    return DATA_PREFIX "solitario/images/title.png";
}

const char* GameSelectorSolitario::GetSceneBackgroundFile(
    SceneBackgroundContext context) const {
    if (context != SceneBackgroundContext::MainScreen &&
        context != SceneBackgroundContext::GameScreen &&
        context != SceneBackgroundContext::OptionsScreen) {
        return NULL;
    }

    const GameSettings* settings = GameSettings::GetSettings();
    std::map<std::string, std::string>::const_iterator backgroundOption =
        settings->GameOptions.find(GAMESET::SceneBackgroundOptionKey);
    if (backgroundOption == settings->GameOptions.end()) {
        return NULL;
    }
    if (backgroundOption->second == "Commessaggio") {
        return DATA_PREFIX "solitario/images/commessaggio.jpg";
    }
    if (backgroundOption->second == "Mantova") {
        return DATA_PREFIX "solitario/images/mantova.jpg";
    }
    return NULL;
}

void GameSelectorSolitario::InitializeGameSettings() {
    GameSettings* settings = GameSettings::GetSettings();
    if (settings->GameOptions.find(GAMESET::SceneBackgroundOptionKey) ==
        settings->GameOptions.end()) {
        settings->GameOptions[GAMESET::SceneBackgroundOptionKey] = "Mantova";
    }
}

void GameSelectorSolitario::ApplyLoadedSettings() {
    GameSettings* settings = GameSettings::GetSettings();
    if (settings->BackgroundType != BackgroundTypeEnum::Black &&
        settings->BackgroundType != BackgroundTypeEnum::Image) {
        settings->BackgroundType = BackgroundTypeEnum::Image;
    }
    if (settings->GameOptions[GAMESET::SceneBackgroundOptionKey] !=
            "Commessaggio" &&
        settings->GameOptions[GAMESET::SceneBackgroundOptionKey] != "Mantova") {
        settings->GameOptions[GAMESET::SceneBackgroundOptionKey] = "Mantova";
    }
}

GameSelector* CreateGameSelector() {
    return new GameSelectorSolitario();
}
