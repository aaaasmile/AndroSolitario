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

// Helpers to keep the help page content readable. The images live in the
// assets folder under invido/images (DATA_PREFIX is added by GameHelp).
static void helpText(HelpPage& page, const char* text) {
    page.Items.push_back({HelpItemType::TEXT, text, ""});
}

static void helpParagraph(HelpPage& page) {
    page.Items.push_back({HelpItemType::PARAGRAPH_BREAK, "", ""});
}

static void helpNewLine(HelpPage& page) {
    page.Items.push_back({HelpItemType::NEW_LINE, "", ""});
}

static void helpImage(HelpPage& page, const char* imagePath) {
    page.Items.push_back({HelpItemType::IMAGE, "", imagePath});
}

void fncBind_GetHelpPagesInvidoENG(void* self, std::vector<HelpPage>& pages) {
    TRACE_DEBUG("[fncBind_GetHelpPages] build pages for Invido ENG\n");
    pages.clear();

    HelpPage page;
    page.Title = "Introduction";
    helpText(page,
             "This program is a simulation of the Invido card game for two "
             "players. Invido is a card game played in the Casalasco and "
             "Oglio Po area.");
    helpNewLine(page);
    helpImage(page, "invido/images/help_ingame00.jpg");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Playing a card";
    helpText(page, "When it is your turn, you can play a card by:");
    helpNewLine(page);
    helpText(page, " - clicking on it with the right mouse button;");
    helpText(page,
             " - double clicking on it with the left mouse button (double tap "
             "on a touch screen);");
    helpText(page, " - dragging it into the middle of the table.");
    helpParagraph(page);
    helpText(page,
             "Before playing a card you must answer all pending calls.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Using the program";
    helpText(page,
             "Calls are made with the buttons that appear on the right side "
             "of the window.");
    helpParagraph(page);
    helpText(page,
             "Next to the cards, 3 LEDs show the state of the hand: light "
             "green means trick won, blue means trick drawn, red means trick "
             "lost.");
    helpParagraph(page);
    helpText(page,
             "The Ace of Swords always points to the player whose turn it "
             "is.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Vado dentro";
    helpText(page,
             "Instead of showing a card, you can play it face down (\"Vado "
             "dentro\"): the covered card always loses the trick, and the "
             "opponent does not see it.");
    helpParagraph(page);
    helpText(page,
             "To play \"Vado dentro\", drag the card onto the stack of the "
             "remaining deck.");
    helpNewLine(page);
    helpImage(page, "invido/images/help_ingame_vadodentro.jpg");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Score display";
    helpText(page,
             "The match score of both players is always shown on the right "
             "side, using the traditional Invido notation.");
    helpParagraph(page);
    helpText(page,
             "Instead of numbers two symbols are used: the line (canèla) is "
             "worth 1 point and the egg (oef) is worth 3 points. A player's "
             "score is the sum of all their lines and eggs.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Objective and deck";
    helpText(page,
             "The goal of Invido is to reach or exceed 24 points.");
    helpParagraph(page);
    helpText(page,
             "The game uses a Briscola deck reduced to 32 cards: the same "
             "deck as for Briscola, but without the 4s and 5s.");
    helpParagraph(page);
    helpText(page,
             "The card ranking is the same as in Tressette: the 3 is the "
             "highest card, followed by the 2, the Ace, the King, the Knight "
             "(Cavallo), the Jack (Fante), the 7 and the 6.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Hand score";
    helpText(page,
             "After shuffling, the dealer gives 3 cards to the opponent and 3 "
             "to themselves. Then the hand (giocata) begins. Its score starts "
             "at 1 point (canèla), but can change with the calls:");
    helpNewLine(page);
    helpText(page, " - 1: starting value");
    helpText(page, " - 3: call \"Invido\"");
    helpText(page, " - 6: call \"Tras mas\"");
    helpText(page, " - 9: call \"Tras mas nof\"");
    helpText(page, " - 12: call \"Fuori gioco\"");
    helpText(page, " - 24: call \"Partita\"");
    helpText(page, " - 0: hand cancelled (\"A monte\")");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Playing the tricks";
    helpText(page,
             "The player without the deck leads the trick: they can play a "
             "card or make a call. A call changes the current score of the "
             "hand (see the Calls section).");
    helpParagraph(page);
    helpText(page,
             "The trick ends when both players have played a card. It goes "
             "to the player with the higher card. If both cards have the "
             "same value, the trick is a draw.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "End of the hand";
    helpText(page,
             "A hand ends when a player wins 2 tricks or, after a drawn "
             "trick, when a player has won the first trick. If all three "
             "tricks are drawn, the hand is a draw and no points are given.");
    helpNewLine(page);
    helpImage(page, "invido/images/help_ingame.jpg");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Example 1 (part 1)";
    helpText(page, "Player 1: 3 of Cups, 2 of Batons, Ace of Swords");
    helpText(page, "Player 2: 6 of Swords, 7 of Cups, King of Coins");
    helpParagraph(page);
    helpText(page, "It is Player 2's turn (P2).");
    helpText(page, " - P2 calls \"A monte\": their cards are low.");
    helpText(page, " - P1 answers \"No\": their cards are good.");
    helpText(page, " - P2 plays the King of Coins.");
    helpText(page,
             " - P1 plays the Ace of Swords and wins the trick (the Ace beats "
             "the King).");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Example 1 (part 2)";
    helpText(page,
             "P1 has won the first trick and holds a 3: they can no longer "
             "lose the hand. P1 wants to raise the stake.");
    helpText(page, " - P1 calls \"Invido\".");
    helpText(page,
             "P2 has low cards and tries to cancel the hand.");
    helpText(page, " - P2 calls \"A monte\". P1 answers \"No\".");
    helpText(page,
             "Now P2 can accept the Invido or leave without playing, losing "
             "the current score (1 point).");
    helpText(page, " - P2 says \"Vado via\" (I leave).");
    helpText(page, "The hand ends and P1 wins one point.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Example 2";
    helpText(page, "Player 1: King of Swords, 2 of Batons, 6 of Cups");
    helpText(page, "Player 2: 6 of Swords, 3 of Coins, Jack of Batons");
    helpParagraph(page);
    helpText(page,
             " - P1 plays the 2 of Batons, the highest card, to secure the "
             "first trick.");
    helpText(page,
             " - P2 can take the 2 and win the first trick: P2 calls "
             "\"Invido\".");
    helpText(page,
             " - P1 would hardly win with the 6 and the King: P1 calls "
             "\"A monte\".");
    helpText(page,
             " - P2 fears a \"Tras mas\" and accepts: \"Va bene\".");
    helpText(page, "The hand is cancelled and no points are given.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Example 3 (part 1)";
    helpText(page, "Player 1: King of Swords, 2 of Batons, Ace of Cups");
    helpText(page, "Player 2: 2 of Swords, 3 of Coins, Jack of Batons");
    helpParagraph(page);
    helpText(page, " - P1 plays the 2 of Batons.");
    helpText(page, " - P2 plays the 2 of Swords: the first trick is a draw.");
    helpText(page,
             "Whoever wins the second trick (or the third, after another "
             "draw) wins the hand. P2 has a big advantage: they play after "
             "seeing the opponent's card and hold a 3.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Example 3 (part 2)";
    helpText(page, " - P1 dares a call: \"Invido\".");
    helpText(page, " - P2 is not afraid and says \"Va bene\".");
    helpText(page, " - P1 plays the Ace of Cups.");
    helpText(page,
             " - P2 knows they have won and calls \"Tras mas\".");
    helpText(page,
             " - P1 thinks P2 is bluffing and calls \"Tras mas nof\": an "
             "implicit acceptance plus a new raise.");
    helpText(page, " - P2 raises again: \"Fuori gioco\".");
    helpText(page,
             " - The stake is now 9 points. P1 calls \"Partita\", the "
             "maximum, and P2 says \"Va bene\".");
    helpText(page, " - P2 plays the 3 and wins the hand and the match.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Calls (1/3)";
    helpText(page,
             "You could reach 24 points without any call, winning one point "
             "at a time. In practice this never happens: calls are frequent.");
    helpParagraph(page);
    helpText(page,
             "Score calls: \"Invido\" (3), \"Tras mas\" (6), \"Tras mas nof\" "
             "(9), \"Fuori gioco\" (12), \"Partita\" (24).");
    helpParagraph(page);
    helpText(page,
             "A score call can be answered with \"Va bene\", \"Vado via\", a "
             "higher score call or \"A monte\".");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Calls (2/3)";
    helpText(page,
             "A score call is allowed only for the score immediately above "
             "the current one: at 1 point only \"Invido\", at Invido only "
             "\"Tras mas\", and so on up to Partita.");
    helpParagraph(page);
    helpText(page,
             "The raise must also come from the opponent of the player who "
             "raised last. Example: P1 calls \"Invido\", P2 says \"Va bene\": "
             "only P2 may call \"Tras mas\".");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Calls (3/3)";
    helpText(page,
             "A score call needs an answer. To refuse the raise you must say "
             "\"Vado via\", losing the score held before the call. Example: "
             "P1 calls \"Invido\", P2 answers \"Tras mas\", P1 says \"Vado "
             "via\": P2 wins 3 points.");
    helpParagraph(page);
    helpText(page,
             "\"A monte\" can be called at any time; if accepted, it cancels "
             "the hand. It pauses the game until the answer: after a \"No\" "
             "the game resumes from where it stopped.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Special cases";
    helpText(page,
             "If a hand ends with both players at 23, the match does not end "
             "at 24: the score is reset and the match is played to 8 points.");
    helpParagraph(page);
    helpText(page,
             "If both players then reach 7, the score is reset again, as for "
             "23-23. This goes on until a player reaches or exceeds 8 points "
             "without a 7-7 tie.");
    helpParagraph(page);
    helpText(page,
             "The 7-7 reset happens only after a 23-23 tie in the same "
             "match.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Program features";
    helpText(page,
             "For simplicity, the only answers to \"A monte\" are \"No\" and "
             "\"Va bene\". In real games implicit answers are common: "
             "\"Invido\" in answer to \"A monte\" means \"No\" followed by "
             "the call \"Invido\".");
    helpParagraph(page);
    helpText(page,
             "Playing a card is not an implicit \"Va bene\" to a score call: "
             "before playing a card you must answer all pending calls.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "About Invido";
    helpText(page, "Author: Igor Sarzi Sartori");
    helpText(page, "Web: invido.it");
    helpText(page, "Mail: 6colpiunbucosolo (@) gmx.net");
    pages.push_back(page);
}

void fncBind_GetHelpPagesInvidoITA(void* self, std::vector<HelpPage>& pages) {
    TRACE_DEBUG("[fncBind_GetHelpPages] build pages for Invido ITA\n");
    pages.clear();

    HelpPage page;
    page.Title = "Introduzione";
    helpText(page,
             "Il programma è una simulazione del gioco di carte dell'Invido a "
             "due giocatori. L'Invido è un gioco di carte che si pratica "
             "nella zona del Casalasco e Oglio Po.");
    helpNewLine(page);
    helpImage(page, "invido/images/help_ingame00.jpg");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Giocare una carta";
    helpText(page, "Quando tocca a te, puoi giocare una carta:");
    helpNewLine(page);
    helpText(page, " - con un click del tasto destro del mouse sulla carta;");
    helpText(page,
             " - con un doppio click del tasto sinistro sulla carta (doppio "
             "tocco sullo schermo touch);");
    helpText(page, " - trascinando la carta nel mezzo del tavolo.");
    helpParagraph(page);
    helpText(page,
             "Prima di giocare una carta bisogna avere risposto a tutte le "
             "domande in sospeso.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Uso del programma";
    helpText(page,
             "Le chiamate si effettuano con i pulsanti che via via compaiono "
             "sulla parte destra della finestra.");
    helpParagraph(page);
    helpText(page,
             "Al fianco delle carte, 3 led segnalano lo stato della giocata: "
             "verde chiaro mano vinta, blu mano patta, rosso mano persa.");
    helpParagraph(page);
    helpText(page,
             "L'asso di spade punta sempre il giocatore che deve giocare.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Vado dentro";
    helpText(page,
             "Invece di scoprire una carta, la si può giocare coperta "
             "(\"Vado dentro\"): la carta coperta perde sempre la mano e "
             "l'avversario non la vede.");
    helpParagraph(page);
    helpText(page,
             "Per andare dentro, trascina la carta sopra il mazzo delle carte "
             "rimanenti.");
    helpNewLine(page);
    helpImage(page, "invido/images/help_ingame_vadodentro.jpg");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Punteggio riportato";
    helpText(page,
             "Il punteggio della partita dei due giocatori è sempre mostrato "
             "nella parte destra, con la notazione propria dell'Invido.");
    helpParagraph(page);
    helpText(page,
             "Al posto dei numeri si usano due simboli: la linea (canèla) "
             "vale 1 punto e l'ovetto (oef) vale 3 punti. Il punteggio di "
             "ciascun giocatore è la somma di linee e ovetti.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Scopo e mazzo";
    helpText(page,
             "Lo scopo del gioco dell'Invido consiste nel raggiungere o "
             "superare i 24 punti.");
    helpParagraph(page);
    helpText(page,
             "Il gioco si svolge con un mazzo di carte da briscola ridotto a "
             "32 carte: è lo stesso mazzo della briscola, ma senza i 4 e i 5.");
    helpParagraph(page);
    helpText(page,
             "L'ordine d'importanza delle carte è lo stesso del tressette: il "
             "3 è la carta più alta, poi seguono il 2, l'asso, il re, il "
             "cavallo, il fante, il sette e il sei.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Punteggio della giocata";
    helpText(page,
             "Mescolate le carte, il mazziere distribuisce 3 carte "
             "all'avversario e 3 per sé. La giocata ha inizio. Il punteggio "
             "parte da 1 punto (canèla), ma può variare con le chiamate:");
    helpNewLine(page);
    helpText(page, " - 1: valore iniziale");
    helpText(page, " - 3: chiamata \"Invido\"");
    helpText(page, " - 6: chiamata \"Tras mas\"");
    helpText(page, " - 9: chiamata \"Tras mas nof\"");
    helpText(page, " - 12: chiamata \"Fuori gioco\"");
    helpText(page, " - 24: chiamata \"Partita\"");
    helpText(page, " - 0: giocata andata \"a monte\"");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Svolgimento della mano";
    helpText(page,
             "Il giocatore che non ha il mazzo inizia la mano: può giocare "
             "una carta oppure effettuare una chiamata. La chiamata serve per "
             "cambiare il punteggio corrente della giocata (vedi sezione "
             "Chiamate).");
    helpParagraph(page);
    helpText(page,
             "La mano termina quando entrambi i giocatori hanno giocato una "
             "carta ed è assegnata a chi ha giocato la carta più alta. Se le "
             "carte hanno lo stesso valore, la mano finisce patta.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Fine della giocata";
    helpText(page,
             "La giocata termina quando un giocatore vince 2 mani oppure, "
             "dopo una mano patta, quando un giocatore ha conquistato la "
             "prima mano. Se tutte e tre le mani finiscono patte, la giocata "
             "è patta e non assegna punti.");
    helpNewLine(page);
    helpImage(page, "invido/images/help_ingame.jpg");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Esempio di giocata 1 (parte 1)";
    helpText(page, "Giocatore 1: 3 coppe, 2 bastoni, 1 spade");
    helpText(page, "Giocatore 2: 6 spade, 7 coppe, re denari");
    helpParagraph(page);
    helpText(page, "Tocca al Giocatore 2 (G2).");
    helpText(page,
             " - G2 chiama \"A monte\" in quanto le sue carte sono basse.");
    helpText(page,
             " - G1 risponde \"No\" in quanto le sue carte sono buone.");
    helpText(page, " - G2 gioca il re di denari.");
    helpText(page,
             " - G1 gioca l'asso di spade e vince la mano (l'asso è più "
             "grande del re).");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Esempio di giocata 1 (parte 2)";
    helpText(page,
             "G1 ha vinto la prima mano e ha in mano un 3: non può più "
             "perdere la giocata. Gli conviene aumentare la posta.");
    helpText(page, " - G1 chiama \"Invido\".");
    helpText(page,
             "G2 ha carte basse e tenta di annullare la giocata.");
    helpText(page, " - G2 chiama \"A monte\". G1 risponde \"No\".");
    helpText(page,
             "Ora G2 può accettare l'Invido oppure andare via senza giocare "
             "le carte, perdendo il punteggio attuale (1 punto).");
    helpText(page, " - G2 dice \"Vado via\".");
    helpText(page, "La giocata è terminata e G1 vince un punto.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Esempio di giocata 2";
    helpText(page, "Giocatore 1: re spade, 2 bastoni, 6 coppe");
    helpText(page, "Giocatore 2: 6 spade, 3 denari, fante di bastoni");
    helpParagraph(page);
    helpText(page,
             " - Per assicurarsi la prima mano, G1 gioca la carta più alta: "
             "il 2 di bastoni.");
    helpText(page,
             " - G2 può prendere il 2 e vincere la prima mano: chiama "
             "\"Invido\".");
    helpText(page,
             " - G1 difficilmente recupererebbe con il 6 e il re: chiama "
             "\"A monte\".");
    helpText(page,
             " - G2 teme un \"Tras mas\" e accetta: \"Va bene\".");
    helpText(page, "La giocata termina a monte e nessun punto viene assegnato.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Esempio di giocata 3 (parte 1)";
    helpText(page, "Giocatore 1: re spade, 2 bastoni, 1 coppe");
    helpText(page, "Giocatore 2: 2 spade, 3 denari, fante di bastoni");
    helpParagraph(page);
    helpText(page, " - G1 gioca il 2 di bastoni.");
    helpText(page, " - G2 gioca il 2 di spade: la prima mano è patta.");
    helpText(page,
             "Chi conquista la seconda mano (o, dopo un'altra patta, la "
             "terza) vince la giocata. G2 è avvantaggiato: gioca dopo avere "
             "visto la carta dell'avversario e ha un 3.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Esempio di giocata 3 (parte 2)";
    helpText(page,
             " - G1 gioca d'anticipo con una chiamata ardita: \"Invido\".");
    helpText(page,
             " - G2 non teme l'aumento della posta e dice \"Va bene\".");
    helpText(page, " - G1 gioca l'1 di coppe.");
    helpText(page,
             " - G2 sa di avere vinto e chiama \"Tras mas\".");
    helpText(page,
             " - G1 crede che G2 stia bluffando e chiama \"Tras mas nof\": "
             "accetta implicitamente e rilancia.");
    helpText(page, " - G2 rilancia di nuovo: \"Fuori gioco\".");
    helpText(page,
             " - La posta è di 9 punti. G1 chiama \"Partita\", il massimo, e "
             "G2 dice \"Va bene\".");
    helpText(page, " - G2 gioca il 3 e vince giocata e partita.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Chiamate (1/3)";
    helpText(page,
             "Si possono raggiungere i 24 punti senza mai chiamare nulla, "
             "vincendo un punto alla volta. In pratica non succede mai: le "
             "chiamate sono frequenti.");
    helpParagraph(page);
    helpText(page,
             "Chiamate di punteggio: \"Invido\" (3), \"Tras mas\" (6), "
             "\"Tras mas nof\" (9), \"Fuori gioco\" (12), \"Partita\" (24).");
    helpParagraph(page);
    helpText(page,
             "Ad una chiamata di punteggio si risponde con \"Va bene\", "
             "\"Vado via\", una controchiamata di punteggio oppure con "
             "\"A monte\".");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Chiamate (2/3)";
    helpText(page,
             "La chiamata di punteggio è ammessa solo se il punteggio "
             "chiamato è immediatamente superiore a quello corrente: a 1 "
             "punto solo \"Invido\", a invido solo \"Tras mas\" e così via "
             "fino a partita.");
    helpParagraph(page);
    helpText(page,
             "Inoltre la chiamata deve venire dall'avversario di chi ha "
             "alzato la posta. Esempio: G1 chiama \"Invido\", G2 dice \"Va "
             "bene\": solo G2 può chiamare \"Tras mas\".");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Chiamate (3/3)";
    helpText(page,
             "Ad una chiamata di punteggio bisogna rispondere. Per rifiutarla "
             "si dice \"Vado via\", perdendo il punteggio al momento della "
             "chiamata. Esempio: G1 chiama \"Invido\", G2 risponde \"Tras "
             "mas\", G1 dice \"Vado via\": G2 vince 3 punti.");
    helpParagraph(page);
    helpText(page,
             "\"A monte\" si può chiamare in qualsiasi momento e, se "
             "accettata, annulla la giocata. Sospende il gioco fino alla "
             "risposta: dopo un \"No\" si riprende da dove si era interrotto.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Casi speciali";
    helpText(page,
             "Se una giocata termina con entrambi i giocatori sul 23 pari, la "
             "partita non termina ai 24 punti: il punteggio si azzera e si "
             "gioca agli 8 punti.");
    helpParagraph(page);
    helpText(page,
             "Se poi i giocatori si trovano sul 7 pari, il punteggio si "
             "azzera di nuovo, come per il 23 pari. Si continua finché un "
             "giocatore raggiunge o supera gli 8 punti senza andare sul 7-7.");
    helpParagraph(page);
    helpText(page,
             "L'azzeramento sul 7-7 avviene solo se nella stessa partita si "
             "è prima raggiunto il 23-23.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Particolarità del programma";
    helpText(page,
             "Per semplicità, alle chiamate \"A monte\" le sole risposte "
             "ammesse sono \"No\" e \"Va bene\". In partite reali vi sono "
             "spesso risposte implicite: \"Invido\" ad un \"A monte\" implica "
             "\"No\" e la successiva chiamata \"Invido\".");
    helpParagraph(page);
    helpText(page,
             "Non è supportato il \"Va bene\" implicito giocando una carta: "
             "prima di giocare bisogna avere risposto a tutte le domande in "
             "sospeso.");
    pages.push_back(page);

    page = HelpPage();
    page.Title = "Sull'Invido";
    helpText(page, "Autore: Igor Sarzi Sartori");
    helpText(page, "Web: invido.it");
    helpText(page, "Mail: 6colpiunbucosolo (@) gmx.net");
    pages.push_back(page);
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
                                    DATA_PREFIX
                                    "invido/music/wolmer-invido.ogg");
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
    if (context == SceneBackgroundContext::MainScreen ||
        context == SceneBackgroundContext::OptionsScreen) {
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
