#include "raylib.h"
#include <cstdlib>
#include <ctime>
#include <string>
#include <utility> // for swap()
using namespace std;

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 720;

const int MAX_CARDS = 108;
const int MAX_PLAYERS = 4;

const float CARD_W = 105.0f;
const float CARD_H = 155.0f;
const float HAND_Y = 485.0f;
const float BOT_DELAY = 1.0; // 1 second delay before bot plays its turn

// 3 screens, the states are stored as an enum
enum GameScreen {
    SCREEN_MENU,
    SCREEN_GAME,
    SCREEN_GAMEOVER
};

struct Card {
    string colour; // "Red", "Green", "Blue", "Yellow", "Wild"
    string value;  // "0"-"9", "Skip", "Reverse", "+2", "Wild", "+4"
};

struct Player {
    string name;
    bool isHuman;
    Card inventory[MAX_CARDS];
    int cardCount;
};

// gui helper functions
Color getColor(string colour);
float getCardStep(int cardCount);
void drawButton(Rectangle rec, const char* text, int fontSize, Color bg, Color fg);
void drawCardUI(Card card, float x, float y, float w, float h);

// game logic functions
void generateDeck(Card deck[]);
void shuffleDeck(Card deck[], int deckSize);
void startGame(int numBots, Player players[], int& numPlayers, Card drawPile[], int& drawCount, Card discardPile[], int& discardCount, int& currentPlayer, int& direction, string& statusMsg);
bool isPlayable(Card currentCard, Card topCard);
int getNextPlayer(int current, int direction, int numPlayers);
void reshuffleDiscard(Card drawPile[], int& drawCount, Card discardPile[], int& discardCount);
void drawCard(Player& player, Card drawPile[], int& drawCount, Card discardPile[], int& discardCount);
void playCard(Player players[], int numPlayers, int& currentPlayer, int& direction, int cardIdx, Card drawPile[], int& drawCount, Card discardPile[], int& discardCount,
    string chosenColor, string& statusMsg);
bool checkForWin(Player player);

int main() {
    srand(time(0));
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "UNO");
    SetTargetFPS(60);

    // theme colours
    Color greyGreen = { 120, 152, 125, 255 };
    Color panelDark = { 58, 82, 63, 255 };
    Color btnNormal = { 235, 240, 236, 255 };
    Color btnHover = { 210, 222, 212, 255 };
    Color btnSelected = { 46, 125, 79, 255 };
    Color playColor = { 200, 60, 50, 255 };
    Color playHover = { 220, 80, 70, 255 };

    // game state variables (has current play index, the direction etc.) 
    GameScreen currentScreen = SCREEN_MENU;
    Player players[MAX_PLAYERS];
    Card drawPile[MAX_CARDS];
    Card discardPile[MAX_CARDS];
    int numPlayers = 2;
    int drawCount = 0;
    int discardCount = 0;
    int currentPlayer = 0;
    int direction = 1; // +1 = clockwise, -1 = counter-clockwise
    int selectedBots = 1;

    float botTimer = BOT_DELAY;
    bool waitingWild = false;      // true when player must pick a Wild / +4 colour
    bool waitingPlayDrawn = false; // True when player drew a playable card
    int pendingCardIdx = -1;       // Index of the Wild or drawn card waiting for a choice
    string statusMsg = ""; // empty strings for status and winner, will be appended when used.
    string winner = "";

    // Menu UI layout
    Rectangle botButtons[3] = {
        { 305, 290, 200, 65 },
        { 540, 290, 200, 65 },
        { 775, 290, 200, 65 }
    };
    const char* botLabels[3] = { "1 AI BOT", "2 AI BOTS", "3 AI BOTS" };
    Rectangle playBtn = { 510, 425, 260, 80 };

    // In-game UI layout
    Rectangle menuBtn = { 25, 25, 100, 45 };
    Rectangle drawPileRec = { 490, 140, 120, 175 };
    Rectangle discardRec = { 670, 140, 120, 175 };

    // Wild colour picker buttons (shown when waitingWild is true)
    Rectangle wildBtns[4] = {
        { 450, 205, 180, 55 }, // Red
        { 650, 205, 180, 55 }, // Green
        { 450, 278, 180, 55 }, // Blue
        { 650, 278, 180, 55 }  // Yellow
    };
    string wildNames[4] = { "Red", "Green", "Blue", "Yellow" };

    // Play/Keep buttons (shown when waitingPlayDrawn is true aka a player draws a card and it is playable)
    Rectangle playDrawnBtn = { 470, 250, 155, 55 };
    Rectangle keepDrawnBtn = { 655, 250, 155, 55 };

    Rectangle playAgainBtn = { 430, 355, 195, 65 };
    Rectangle backMenuBtn = { 655, 355, 195, 65 };

    while (!WindowShouldClose()) {
        Vector2 mousePos = GetMousePosition();
        bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        int hoveredCard = -1;

        // checking game state each frame
        if (currentScreen == SCREEN_MENU) {
            for (int i = 0; i < 3; i++) {
                if (CheckCollisionPointRec(mousePos, botButtons[i]) && clicked) {
                    selectedBots = i + 1;
                }
            }
            // Start game if play button clicked
            if (CheckCollisionPointRec(mousePos, playBtn) && clicked) {
                startGame(selectedBots, players, numPlayers, drawPile, drawCount,
                    discardPile, discardCount, currentPlayer, direction, statusMsg);
                waitingWild = false;
                waitingPlayDrawn = false;
                pendingCardIdx = -1;
                botTimer = BOT_DELAY;
                currentScreen = SCREEN_GAME;
            }
        }
        else if (currentScreen == SCREEN_GAME) {
            Card topCard = discardPile[discardCount - 1];

            if (CheckCollisionPointRec(mousePos, menuBtn) && clicked) {
                currentScreen = SCREEN_MENU;
            }
            // human is picking a colour for Wild / +4
            else if (waitingWild) {
                for (int i = 0; i < 4; i++) {
                    if (CheckCollisionPointRec(mousePos, wildBtns[i]) && clicked) {
                        waitingWild = false;
                        playCard(players, numPlayers, currentPlayer, direction, pendingCardIdx,
                            drawPile, drawCount, discardPile, discardCount, wildNames[i], statusMsg);
                        pendingCardIdx = -1;
                        if (checkForWin(players[0])) {
                            winner = "You";
                            currentScreen = SCREEN_GAMEOVER;
                        }
                        botTimer = BOT_DELAY;
                        break;
                    }
                }
            }
            // human drew a playable card and needs to click PLAY or KEEP
            else if (waitingPlayDrawn) {
                if (CheckCollisionPointRec(mousePos, playDrawnBtn) && clicked) {
                    Card drawn = players[0].inventory[pendingCardIdx];
                    waitingPlayDrawn = false;

                    // Ask for colour if the drawn card is Wild / +4 (and not the winning card)
                    if (drawn.colour == "Wild" && players[0].cardCount > 1) {
                        waitingWild = true;
                        statusMsg = "Pick a colour for " + drawn.value + "!";
                    }
                    else {
                        playCard(players, numPlayers, currentPlayer, direction, pendingCardIdx,
                            drawPile, drawCount, discardPile, discardCount, "", statusMsg);
                        pendingCardIdx = -1;
                        if (checkForWin(players[0])) {
                            winner = "You";
                            currentScreen = SCREEN_GAMEOVER;
                        }
                        botTimer = BOT_DELAY;
                    }
                }
                else if (CheckCollisionPointRec(mousePos, keepDrawnBtn) && clicked) {
                    waitingPlayDrawn = false;
                    pendingCardIdx = -1;
                    statusMsg = "You kept the card. Turn passed.";
                    currentPlayer = getNextPlayer(currentPlayer, direction, numPlayers);
                    botTimer = BOT_DELAY;
                }
            }
            // normal human turn
            else if (players[currentPlayer].isHuman) {
                Player& human = players[0];
                float step = getCardStep(human.cardCount);
                float totalW = (human.cardCount > 0) ? ((human.cardCount - 1) * step + CARD_W) : 0.0f;
                float startX = (SCREEN_WIDTH - totalW) / 2.0f;

                // Check right-to-left so overlapping cards pick the top one
                for (int i = human.cardCount - 1; i >= 0; i--) {
                    Rectangle cardRec = { startX + i * step, HAND_Y, CARD_W, CARD_H };
                    if (CheckCollisionPointRec(mousePos, cardRec)) {
                        hoveredCard = i;
                        break;
                    }
                }

                // Clicked a card in hand
                if (clicked && hoveredCard != -1) {
                    if (isPlayable(human.inventory[hoveredCard], topCard)) {
                        if (human.inventory[hoveredCard].colour == "Wild" && human.cardCount > 1) {
                            waitingWild = true;
                            pendingCardIdx = hoveredCard;
                            statusMsg = "Pick a colour for " + human.inventory[hoveredCard].value + "!";
                        }
                        else {
                            playCard(players, numPlayers, currentPlayer, direction, hoveredCard,
                                drawPile, drawCount, discardPile, discardCount, "", statusMsg);
                            if (checkForWin(players[0])) {
                                winner = "You";
                                currentScreen = SCREEN_GAMEOVER;
                            }
                            botTimer = BOT_DELAY;
                        }
                    }
                    else {
                        statusMsg = "Can't play that card on " + topCard.colour + " " + topCard.value + ".";
                    }
                }
                // Clicked the Draw Pile
                else if (clicked && CheckCollisionPointRec(mousePos, drawPileRec)) {
                    int oldCount = human.cardCount;
                    drawCard(human, drawPile, drawCount, discardPile, discardCount);

                    if (human.cardCount > oldCount) {
                        int drawnIdx = human.cardCount - 1;
                        Card drawn = human.inventory[drawnIdx];
                        if (isPlayable(drawn, topCard)) {
                            waitingPlayDrawn = true;
                            pendingCardIdx = drawnIdx;
                            statusMsg = "You drew " + drawn.colour + " " + drawn.value + " (playable!).";
                        }
                        else {
                            statusMsg = "You drew " + drawn.colour + " " + drawn.value + ". Turn skipped.";
                            currentPlayer = getNextPlayer(currentPlayer, direction, numPlayers);
                            botTimer = BOT_DELAY;
                        }
                    }
                    // if draw pile is empty
                    else {
                        statusMsg = "No cards left to draw! Turn skipped.";
                        currentPlayer = getNextPlayer(currentPlayer, direction, numPlayers);
                        botTimer = BOT_DELAY;
                    }
                }
            }
            // AI Bot turn
            else {
                botTimer -= GetFrameTime();
                if (botTimer <= 0.0f) {
                    int acting = currentPlayer;
                    bool playedACard = false;

                    // Pick the first playable card 
                    int playIdx = -1;
                    for (int i = 0; i < players[acting].cardCount; i++) {
                        if (isPlayable(players[acting].inventory[i], topCard)) {
                            playIdx = i;
                            break;
                        }
                    }

                    if (playIdx != -1) {
                        playCard(players, numPlayers, currentPlayer, direction, playIdx,
                            drawPile, drawCount, discardPile, discardCount, "", statusMsg);
                        playedACard = true;
                    }
                    else {
                        int oldCount = players[acting].cardCount;
                        drawCard(players[acting], drawPile, drawCount, discardPile, discardCount);
                        // checking for case that drawpile is empty
                        if (players[acting].cardCount > oldCount) {
                            int drawnIdx = players[acting].cardCount - 1;
                            if (isPlayable(players[acting].inventory[drawnIdx], topCard)) {
                                playCard(players, numPlayers, currentPlayer, direction, drawnIdx,
                                    drawPile, drawCount, discardPile, discardCount, "", statusMsg);
                                playedACard = true;
                            }
                            else {
                                statusMsg = players[acting].name + " drew a card and passed.";
                                currentPlayer = getNextPlayer(currentPlayer, direction, numPlayers);
                            }
                        }
                        else {
                            statusMsg = players[acting].name + " couldn't draw and passed.";
                            currentPlayer = getNextPlayer(currentPlayer, direction, numPlayers);
                        }
                    }

                    if (playedACard && checkForWin(players[acting])) {
                        winner = players[acting].name;
                        currentScreen = SCREEN_GAMEOVER;
                    }
                    botTimer = BOT_DELAY;
                }
            }
        }
        // end game screen, also ask player to play again
        else if (currentScreen == SCREEN_GAMEOVER) {
            if (CheckCollisionPointRec(mousePos, playAgainBtn) && clicked) {
                startGame(selectedBots, players, numPlayers, drawPile, drawCount,
                    discardPile, discardCount, currentPlayer, direction, statusMsg);
                waitingWild = false;
                waitingPlayDrawn = false;
                pendingCardIdx = -1;
                botTimer = BOT_DELAY;
                currentScreen = SCREEN_GAME;
            }
            else if (CheckCollisionPointRec(mousePos, backMenuBtn) && clicked) {
                currentScreen = SCREEN_MENU;
            }
        }

        // Drawing from here
        BeginDrawing();
        ClearBackground(greyGreen);

        if (currentScreen == SCREEN_MENU) {
            // making the UNO! title rainbow coloured
            const char* title = "UNO!";
            int fontSize = 110;
            int spacing = fontSize / 10;

            Color rainbow[] = { RED, GOLD, GREEN, BLUE }; 

            int x = (SCREEN_WIDTH - MeasureText(title, fontSize)) / 2;
            // using a For loop to print the title, each letter printed one by one with a different colour
            for (int i = 0; title[i] != '\0'; i++) {
                char letter[2] = { title[i], '\0' };
                DrawText(letter, x, 95, fontSize, rainbow[i]);
                x += MeasureText(letter, fontSize) + spacing;
            }
            for (int i = 0; i < 3; i++) {
                bool hover = CheckCollisionPointRec(mousePos, botButtons[i]);
                bool selected = (selectedBots == i + 1);
                Color bg = selected ? btnSelected : (hover ? btnHover : btnNormal);
                drawButton(botButtons[i], botLabels[i], 24, bg, selected ? WHITE : DARKGRAY);
            }

            bool pHover = CheckCollisionPointRec(mousePos, playBtn);
            drawButton(playBtn, "PLAY", 36, pHover ? playHover : playColor, WHITE);
        }
        else if (currentScreen == SCREEN_GAME) {
            Card topCard = discardPile[discardCount - 1];
            bool isHumanTurn = players[currentPlayer].isHuman && !waitingWild && !waitingPlayDrawn;

            // rendering the top left Menu button
            bool mHover = CheckCollisionPointRec(mousePos, menuBtn);
            drawButton(menuBtn, "MENU", 20, mHover ? btnHover : btnNormal, DARKGRAY);

            // Bot info boxes centered at the top
            int numBots = numPlayers - 1;
            float botW = 210, botH = 72, gap = 30;
            float botStartX = (SCREEN_WIDTH - (numBots * botW + (numBots - 1) * gap)) / 2.0f;

            for (int i = 0; i < numBots; i++) {
                int pIdx = i + 1;
                float bx = botStartX + i * (botW + gap);
                if (currentPlayer == pIdx) {
                    DrawRectangleRounded(Rectangle{ bx - 4, 16, botW + 8, botH + 8 }, 0.15f, 6, YELLOW);
                }
                DrawRectangleRounded(Rectangle{ bx, 20, botW, botH }, 0.15f, 6, panelDark);
                DrawText(players[pIdx].name.c_str(), (int)bx + 16, 30, 24, WHITE);
                string cnt = to_string(players[pIdx].cardCount) + (players[pIdx].cardCount == 1 ? " card" : " cards");
                DrawText(cnt.c_str(), (int)bx + 16, 58, 20, LIGHTGRAY);
                if (players[pIdx].cardCount == 1) {
                    DrawText("UNO!", (int)bx + 140, 32, 20, YELLOW);
                }
            }

            // left info box showing turn, direction, active colour
            DrawRectangleRounded(Rectangle{ 50, 165, 380, 125 }, 0.12f, 6, panelDark);
            string turnText = "Turn: " + players[currentPlayer].name;
            string dirText = (direction == 1) ? "Dir: Clockwise" : "Dir: Counter-CW";
            string colText = "Colour: " + topCard.colour;
            DrawText(turnText.c_str(), 72, 184, 26, isHumanTurn ? YELLOW : WHITE);
            DrawText(dirText.c_str(), 72, 220, 20, WHITE);
            DrawText(colText.c_str(), 72, 252, 20, WHITE);
            DrawRectangle(378, 248, 28, 28, WHITE);
            DrawRectangle(380, 250, 24, 24, getColor(topCard.colour));

            // Draw pile 
            // Makes yellow outline if hovered over drawpile during human turn
            if (isHumanTurn && CheckCollisionPointRec(mousePos, drawPileRec)) {
                DrawRectangleRounded(Rectangle{ drawPileRec.x - 4, drawPileRec.y - 4,
                                                drawPileRec.width + 8, drawPileRec.height + 8 }, 0.12f, 6, YELLOW);
            }
            DrawRectangleRounded(drawPileRec, 0.12f, 6, WHITE);
            DrawRectangleRounded(Rectangle{ drawPileRec.x + 5, drawPileRec.y + 5,
                                            drawPileRec.width - 10, drawPileRec.height - 10 }, 0.10f, 6, BLACK);
            // Drawing the "UNO" written in the draw pile card
            DrawText("UNO", (int)drawPileRec.x + (int)(drawPileRec.width - MeasureText("UNO", 30)) / 2,
                (int)drawPileRec.y + 72, 30, YELLOW);
            string deckLabel = "Draw (" + to_string(drawCount) + ")";
            DrawText(deckLabel.c_str(), (int)drawPileRec.x + (int)(drawPileRec.width - MeasureText(deckLabel.c_str(), 20)) / 2,
                325, 20, WHITE);

            // Top discard card
            drawCardUI(topCard, discardRec.x, discardRec.y, discardRec.width, discardRec.height);
            DrawText("Top Card", (int)discardRec.x + (int)(discardRec.width - MeasureText("Top Card", 20)) / 2,
                325, 20, WHITE);

            // Status bar
            DrawRectangleRounded(Rectangle{ 50, 375, 1180, 50 }, 0.2f, 6, panelDark);
            int msgW = MeasureText(statusMsg.c_str(), 24);
            DrawText(statusMsg.c_str(), (SCREEN_WIDTH - msgW) / 2, 388, 24, WHITE);

            // Human player hand along the bottom
            Player& human = players[0];
            float step = getCardStep(human.cardCount);
            float totalW = (human.cardCount > 0) ? ((human.cardCount - 1) * step + CARD_W) : 0.0f;
            float startX = (SCREEN_WIDTH - totalW) / 2.0f;

            for (int i = 0; i < human.cardCount; i++) {
                bool playable = isPlayable(human.inventory[i], topCard);
                float cx = startX + i * step;
                float cy = (isHumanTurn && playable && i == hoveredCard) ? (HAND_Y - 15.0f) : HAND_Y;

                // yellow outline around playable cards on human's turn
                if (isHumanTurn && playable) {
                    DrawRectangleRounded(Rectangle{ cx - 4, cy - 4, CARD_W + 8, CARD_H + 8 }, 0.12f, 6, YELLOW);
                }
                drawCardUI(human.inventory[i], cx, cy, CARD_W, CARD_H);
            }

            string handLabel = "Your cards: " + to_string(human.cardCount) + "    (Yellow means playable)";
            DrawText(handLabel.c_str(), (SCREEN_WIDTH - MeasureText(handLabel.c_str(), 20)) / 2, 665, 20, WHITE);

            // wild colour picker box as a popup
            if (waitingWild) {
                DrawRectangleRounded(Rectangle{ 420, 140, 440, 215 }, 0.1f, 6, panelDark);
                DrawText("Pick a Colour", (SCREEN_WIDTH - MeasureText("Pick a Colour", 26)) / 2, 158, 26, WHITE);
                for (int i = 0; i < 4; i++) {
                    Color txtCol = (wildNames[i] == "Yellow") ? BLACK : WHITE;
                    drawButton(wildBtns[i], wildNames[i].c_str(), 24, getColor(wildNames[i]), txtCol);
                }
            }
            // play drawn card? box, also a pop up
            else if (waitingPlayDrawn) {
                Card drawn = players[0].inventory[pendingCardIdx];
                DrawRectangleRounded(Rectangle{ 440, 155, 400, 185 }, 0.1f, 6, panelDark);
                string prompt = "Play " + drawn.colour + " " + drawn.value + "?";
                DrawText(prompt.c_str(), (SCREEN_WIDTH - MeasureText(prompt.c_str(), 26)) / 2, 185, 26, WHITE);
                drawButton(playDrawnBtn, "PLAY", 24, btnSelected, WHITE);
                drawButton(keepDrawnBtn, "KEEP", 24, playColor, WHITE);
            }
        }
        else if (currentScreen == SCREEN_GAMEOVER) {
            DrawRectangleRounded(Rectangle{ 390, 200, 500, 280 }, 0.1f, 6, panelDark);
            string winText = (winner == "You") ? "YOU WIN!" : (winner + " WINS!");
            DrawText(winText.c_str(), (SCREEN_WIDTH - MeasureText(winText.c_str(), 52)) / 2, 250, 52, YELLOW);

            bool aHover = CheckCollisionPointRec(mousePos, playAgainBtn);
            bool bHover = CheckCollisionPointRec(mousePos, backMenuBtn);
            drawButton(playAgainBtn, "PLAY AGAIN", 22, aHover ? Color{ 62, 150, 96, 255 } : btnSelected, WHITE);
            drawButton(backMenuBtn, "MAIN MENU", 22, bHover ? playHover : playColor, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}


Color getColor(string colour) {
    if (colour == "Red")    return Color{ 215, 45, 45, 255 };
    if (colour == "Green")  return Color{ 46, 155, 76, 255 };
    if (colour == "Blue")   return Color{ 32, 108, 200, 255 };
    if (colour == "Yellow") return Color{ 235, 190, 20, 255 };
    return Color{ 35, 35, 40, 255 }; // Wild
}

// Shrinks spacing between hand cards when you have more than 10 cards, gets the distance from start of one card's x pos to the next card's x pos
float getCardStep(int cardCount) {
    float step = CARD_W + 10.0f;
    if (cardCount > 1 && (cardCount - 1) * step + CARD_W > 1200.0f) {
        step = (1200.0f - CARD_W) / (cardCount - 1);
    }
    return step;
}

void drawButton(Rectangle rec, const char* text, int fontSize, Color bg, Color fg) {
    DrawRectangleRounded(rec, 0.2f, 6, bg);
    int tx = (int)(rec.x + (rec.width - MeasureText(text, fontSize)) / 2);
    int ty = (int)(rec.y + (rec.height - fontSize) / 2);
    DrawText(text, tx, ty, fontSize, fg);
}

// Simple card rendering function. white border + coloured rectangle + centered value text
void drawCardUI(Card card, float x, float y, float w, float h) {
    Color bg = getColor(card.colour);
    Color textColor = (card.colour == "Yellow") ? BLACK : WHITE;

    DrawRectangleRounded(Rectangle{ x, y, w, h }, 0.12f, 6, WHITE);
    DrawRectangleRounded(Rectangle{ x + 5, y + 5, w - 10, h - 10 }, 0.10f, 6, bg);

    string label = (card.value == "Reverse") ? "Rev" : card.value;
    int fontSize = (label.length() >= 4) ? 26 : 34;
    int textW = MeasureText(label.c_str(), fontSize);
    DrawText(label.c_str(), (int)(x + (w - textW) / 2), (int)(y + (h - fontSize) / 2), fontSize, textColor);

    // If a Wild / +4 already has a chosen colour, show that colour name near the top
    if ((card.value == "Wild" || card.value == "+4") && card.colour != "Wild") {
        int smallW = MeasureText(card.colour.c_str(), 16);
        DrawText(card.colour.c_str(), (int)(x + (w - smallW) / 2), (int)(y + 18), 16, textColor);
    }
}

// initialize deck
void generateDeck(Card deck[]) {
    string colours[4] = { "Red", "Green", "Blue", "Yellow" };
    string values[12] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "Skip", "Reverse", "+2" };
    int deckSize = 0;
    // for each 4 colours
    for (int c = 0; c < 4; c++) {
        // one "0" value card
        deck[deckSize++] = { colours[c], "0" };
        // two of cards from values 1-9 and 2 +2, and 2 reverses per colour
        for (int v = 0; v < 12; v++) {
            deck[deckSize++] = { colours[c], values[v] };
            deck[deckSize++] = { colours[c], values[v] };
        }
    }
    for (int i = 0; i < 4; i++) {
        deck[deckSize++] = { "Wild", "Wild" };
        deck[deckSize++] = { "Wild", "+4" };
    }
}

void shuffleDeck(Card deck[], int deckSize) {
    for (int i = deckSize - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        swap(deck[i], deck[j]);
    }
}

void startGame(int numBots, Player players[], int& numPlayers, Card drawPile[], int& drawCount,
    Card discardPile[], int& discardCount, int& currentPlayer, int& direction, string& statusMsg) {
    numPlayers = numBots + 1;
    drawCount = MAX_CARDS;
    discardCount = 0;
    currentPlayer = 0;
    direction = 1;

    generateDeck(drawPile);
    shuffleDeck(drawPile, MAX_CARDS);

    players[0].name = "You";
    players[0].isHuman = true;
    for (int p = 1; p < numPlayers; p++) {
        players[p].name = "Bot " + to_string(p);
        players[p].isHuman = false;
    }

    // Deal 7 cards to each player
    for (int p = 0; p < numPlayers; p++) {
        for (int c = 0; c < 7; c++) {
            players[p].inventory[c] = drawPile[drawCount - 1];
            drawCount--;
        }
        players[p].cardCount = 7;
    }

    // Make sure the starting top card is a numbered card
    while (drawPile[drawCount - 1].colour == "Wild" || drawPile[drawCount - 1].value == "Skip"
        || drawPile[drawCount - 1].value == "Reverse" || drawPile[drawCount - 1].value == "+2") {
        int j = rand() % drawCount;
        swap(drawPile[drawCount - 1], drawPile[j]);
    }

    discardPile[0] = drawPile[drawCount - 1];
    drawCount--;
    discardCount = 1;
    statusMsg = "Your turn! Click a card or the draw pile.";
}

bool isPlayable(Card currentCard, Card topCard) {
    return (currentCard.colour == topCard.colour ||
        currentCard.value == topCard.value ||
        currentCard.colour == "Wild");
}

int getNextPlayer(int current, int direction, int numPlayers) {
    return (current + direction + numPlayers) % numPlayers;
}

void reshuffleDiscard(Card drawPile[], int& drawCount, Card discardPile[], int& discardCount) {
    if (discardCount <= 1) return;

    Card topCard = discardPile[discardCount - 1];
    for (int i = 0; i < discardCount - 1; i++) {
        if (discardPile[i].value == "Wild" || discardPile[i].value == "+4") {
            discardPile[i].colour = "Wild";
        }
        drawPile[drawCount++] = discardPile[i];
    }

    discardPile[0] = topCard;
    discardCount = 1;
    shuffleDeck(drawPile, drawCount);
}

void drawCard(Player& player, Card drawPile[], int& drawCount, Card discardPile[], int& discardCount) {
    if (drawCount == 0) {
        reshuffleDiscard(drawPile, drawCount, discardPile, discardCount);
    }
    if (drawCount == 0 || player.cardCount >= MAX_CARDS) return;

    player.inventory[player.cardCount++] = drawPile[drawCount - 1];
    drawCount--;
}

void playCard(Player players[], int numPlayers, int& currentPlayer, int& direction,
    int cardIdx, Card drawPile[], int& drawCount, Card discardPile[], int& discardCount,
    string chosenColor, string& statusMsg) {
    Player& p = players[currentPlayer];
    Card played = p.inventory[cardIdx];

    // 1. Place card on discard pile
    discardPile[discardCount++] = played;

    // 2. Shift remaining cards left in player's hand
    for (int i = cardIdx; i < p.cardCount - 1; i++) {
        p.inventory[i] = p.inventory[i + 1];
    }
    p.cardCount--;

    statusMsg = p.name + " played " + played.colour + " " + played.value + "!";

    // 3. Handle Wild / +4 colour selection
    if (played.value == "Wild" || played.value == "+4") {
        if (chosenColor == "") {
            string colours[4] = { "Red", "Green", "Blue", "Yellow" };
            chosenColor = colours[rand() % 4];
        }
        discardPile[discardCount - 1].colour = chosenColor;
        statusMsg = p.name + " played " + played.value + " -> " + chosenColor + "!";
    }

    // 4. Apply special card effects and move turn and also update the status message
    if (played.value == "+4") {
        int next = getNextPlayer(currentPlayer, direction, numPlayers);
        for (int i = 0; i < 4; i++) {
            drawCard(players[next], drawPile, drawCount, discardPile, discardCount);
        }
        statusMsg += " " + players[next].name + " +4 & skipped!";
        currentPlayer = getNextPlayer(next, direction, numPlayers);
    }
    else if (played.value == "+2") {
        int next = getNextPlayer(currentPlayer, direction, numPlayers);
        for (int i = 0; i < 2; i++) {
            drawCard(players[next], drawPile, drawCount, discardPile, discardCount);
        }
        statusMsg += " " + players[next].name + " +2 & skipped!";
        currentPlayer = getNextPlayer(next, direction, numPlayers);
    }
    else if (played.value == "Skip") {
        int next = getNextPlayer(currentPlayer, direction, numPlayers);
        statusMsg += " " + players[next].name + " skipped!";
        currentPlayer = getNextPlayer(next, direction, numPlayers);
    }
    // if two players, then reverse acts as skip
    else if (played.value == "Reverse") {
        if (numPlayers == 2) {
            int next = getNextPlayer(currentPlayer, direction, numPlayers);
            currentPlayer = getNextPlayer(next, direction, numPlayers);
            statusMsg += "Reversed!";
        }
        else {
            direction = -direction;
            currentPlayer = getNextPlayer(currentPlayer, direction, numPlayers);
            statusMsg += " Reversed!";
        }
    }
    else {
        currentPlayer = getNextPlayer(currentPlayer, direction, numPlayers);
    }

    if (p.cardCount == 1) {
        statusMsg += " UNO!";
    }
}

bool checkForWin(Player player) {
    return (player.cardCount == 0);
}