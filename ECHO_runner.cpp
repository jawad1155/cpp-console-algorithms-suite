#include <conio.h>
#include <fstream>
#include <iostream>
#include <string>
#include <windows.h>
using namespace std;

const int startX = 28;
const int startY = 15;
const int MAX_ECHOES = 3;
const int MAX_MOVES = 60;
const int KEY_X = 36;
const int KEY_Y = 15;

int echoX[MAX_ECHOES][MAX_MOVES];
int echoY[MAX_ECHOES][MAX_MOVES];
int echoLen[MAX_ECHOES] = {0};

const int NUM_GUARDS = 2;

int guardX[NUM_GUARDS]    = {25, 10}; // Starting columns
int guardY[NUM_GUARDS]    = {7,  15}; // Row 7 (exit hall) & Row 15 (bottom hall)
int guardDir[NUM_GUARDS]  = {1,  1};  // 1 = right, -1 = left
int guardMinX[NUM_GUARDS] = {20, 5};  // Left turn point for each guard
int guardMaxX[NUM_GUARDS] = {48, 23}; // Right turn point for each guard

const int ROWS = 20;
const int COLS = 61;

char grid[ROWS][COLS] = {
    "############################################################",
    "#                                                          #",
    "#        ########################################          #",
    "#        #                                      #          #",
    "#        #                                      #          #",
    "#   ######     ##################################          #",
    "#   #    #     #                                           #",
    "#   #    #     #                                           #",
    "#   #    #     =                                        X  #",
    "#   # P  #     ##################################          #",
    "#   #    #     #                                #          #",
    "#   #    #     #                                #          #",
    "#   #          #     ################     #######          #",
    "#   ######     #     #              #     #                #",
    "#              #     #              #     #                #",
    "#                                   K     #                #",
    "#   ############     #              #     #                #",
    "#                    #              #     #                #",
    "#                                                          #",
    "############################################################"};

void hideCursor() {
  HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
  CONSOLE_CURSOR_INFO info;
  info.dwSize = 1;
  info.bVisible = FALSE;
  SetConsoleCursorInfo(h, &info);
}


void showCursor() {
  HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
  CONSOLE_CURSOR_INFO info;
  info.dwSize = 10;
  info.bVisible = TRUE;
  SetConsoleCursorInfo(h, &info);
}


void resetCursor() {
  HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
  COORD pos = {0, 0};
  SetConsoleCursorPosition(h, pos);
}


// 1. Check if (x, y) is inside the guard's 4-tile vision beam
bool inAnyGuardBeam(int x, int y) {
    for (int g = 0; g < NUM_GUARDS; g++) {
        if (y != guardY[g]) continue;
        for (int step = 1; step <= 4; step++) {
            if (x == guardX[g] + guardDir[g] * step) return true;
        }
    }
    return false;
}

bool isGuardAt(int x, int y) {
    for (int g = 0; g < NUM_GUARDS; g++) {
        if (x == guardX[g] && y == guardY[g]) return true;
    }
    return false;
}
// 3. Move all guards and bounce each one inside its own range
void moveAllGuards() {
    for (int g = 0; g < NUM_GUARDS; g++) {
        guardX[g] += guardDir[g];
        if (guardX[g] >= guardMaxX[g] || guardX[g] <= guardMinX[g]) {
            guardDir[g] = -guardDir[g];
        }
    }
}

// 4. Reset all guards back to their starting spots
void resetGuards() {
    guardX[0] = 25; guardDir[0] = 1;
    guardX[1] = 10; guardDir[1] = 1;
}



// Save a winning score to scores.txt
void saveScore(string playerName, int loopsUsed, int movesUsed) {
  ofstream file("scores.txt", ios::app); // ios::app adds to the end
  if (file.is_open()) {
    file << playerName << " " << loopsUsed << " " << movesUsed << "\n";
    file.close();
  }
}


// Read and display all saved scores from scores.txt
void showLeaderboard() {
  system("cls");
  showCursor();
  cout << "========================================\n";
  cout << "      ECHO RUNNER - LEADERBOARD\n";
  cout << "========================================\n\n";

  ifstream file("scores.txt");
  if (!file.is_open()) {
    cout << " No scores yet! Beat the vault first.\n";
  } else {
    string name;
    int loops, moves;
    cout << " NAME\t\tLOOPS\tMOVES\n";
    cout << " --------------------------------------\n";
    while (file >> name >> loops >> moves) {
      cout << " " << name << "\t\t" << loops << "\t" << moves << "\n";
    }
    file.close();
  }
  cout << "\n Press any key to return to menu..." << flush;
  getch();
}


void showInstructions() {
  system("cls");
  cout << "========================================\n";
  cout << "           HOW TO PLAY\n";
  cout << "========================================\n\n";
  cout << " 1. Walk @ onto 'P' to open gate '='.\n";
  cout << " 2. Press R to rewind time. Your past\n";
  cout << "    self ('1') replays your path and\n";
  cout << "    holds 'P' so '=' stays open!\n";
  cout << " 3. Grab keycard 'K', dodge guard 'G'\n";
  cout << "    and its '.' vision beam, then\n";
  cout << "    reach exit 'X' to win!\n\n";
  cout << " Arrow keys = MOVE | R = Rewind | Q = Quit\n";
  cout << "\n Press any key to return to menu..." << flush;
  getch();
}


// Main menu returning the player's choice (1-4)
int showMenu() {
  system("cls");
  showCursor();
  cout << "========================================\n";
  cout << "            ECHO RUNNER\n";
  cout << "     A Time-Loop Stealth Puzzle\n";
  cout << "========================================\n\n";
  cout << " 1. Play Game\n";
  cout << " 2. How to Play\n";
  cout << " 3. Leaderboard\n";
  cout << " 4. Quit\n\n";
  cout << " Choose an option (1-4): ";

  int choice;
  cin >> choice;
  return choice;
}


void setColor(int color) {
  SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void playRewindSound() {
  Beep(880, 70);
  Beep(660, 70);
  Beep(440, 100);
}

void playKeySound() {
  Beep(880, 90);
  Beep(1320, 120);
}

void playGateSound() {
  Beep(660, 70);
  Beep(880, 90);
}

void playCaughtSound() {
  Beep(300, 180);
  Beep(220, 220);
}

void playVictorySound() {
  Beep(660, 100);
  Beep(880, 100);
  Beep(1320, 180);
}


void draw_frame(int playerX, int playerY, bool gate_open, bool has_key,
                int loopNum, int moveNum) {
  resetCursor();
  setColor(5);
  cout << "+==========================================================+\n";
  cout << "|             >>>  E C H O   R U N N E R  <<<              |\n";
  cout << "|               [ TIME-LOOP STEALTH PUZZLE ]               |\n";
  cout << "+==========================================================+\n";
  
  setColor(7);

  for (int i = 0; i < ROWS; i++) {
    for (int j = 0; j < COLS - 1; j++) {
      if (playerX == j && playerY == i) {
        setColor(11);
        cout << "@";
      } else if (isGuardAt(j, i)) {
        setColor(12);
        cout << "G";
      } else if (inAnyGuardBeam(j, i) && grid[i][j] == ' ') {
        setColor(12);
        cout << ".";
      } else {
        char echoChar = 0;
        for (int e = 0; e < loopNum; e++) {
          if (echoLen[e] == 0)
            continue;
          int idx = (moveNum < echoLen[e]) ? moveNum : echoLen[e] - 1;
          if (echoX[e][idx] == j && echoY[e][idx] == i) {
            echoChar = char('1' + e);
          }
        }
        if (echoChar != 0) {
          setColor(8);
          cout << echoChar;
        } else if (grid[i][j] == '#') {
          setColor(8);
          cout << char(219);
        } else if (grid[i][j] == '=' && gate_open) {
          cout << " ";
        } else if (grid[i][j] == '=') {
          setColor(10);
          cout << "=";
        } else if (grid[i][j] == 'P' || grid[i][j] == 'K') {
          setColor(14);
          cout << grid[i][j];
        } else if (grid[i][j] == 'X') {
          setColor(10);
          cout << "X";
        } else {
          setColor(7);
          cout << grid[i][j];
        }
      }
    }
    cout << "\n";
  }

  setColor(5);
  cout << "+==========================================================+\n";
  cout << "| ";
  setColor(7);
  cout << "LOOP: " << (loopNum + 1) << "/" << MAX_ECHOES
       << " | MOVES: " << moveNum << "/" << MAX_MOVES
       << " | KEY: ";
  setColor(has_key ? 10 : 14);
  cout << (has_key ? "FOUND " : "LOCKED");
  setColor(7);
  cout << " | GATE: ";
  setColor(gate_open ? 10 : 12);
  cout << (gate_open ? "OPEN" : "CLOSED");
  setColor(5);
  cout << "     |\n";
  cout << "| Arrow keys = MOVE | R = rewind | Q = quit                |\n";
  cout << "+==========================================================+\n";
  setColor(7);
  cout << flush;
}

void play_game() {
  for (int e = 0; e < MAX_ECHOES; e++)
    echoLen[e] = 0;
  grid[KEY_Y][KEY_X] = 'K';
  resetGuards();

  int playerX = startX;
  int playerY = startY;
  bool gate_open = false;
  bool has_key = false;
  int loopNum = 0;
  int moveNum = 0;

  system("cls");
  hideCursor();

  while (true) {
    int nextX = playerX;
    int nextY = playerY;
    bool rewind = false;

    draw_frame(playerX, playerY, gate_open, has_key, loopNum, moveNum);

    int key = getch();
    if (key == 224 || key == 0) {
      key = getch();
      if (key == 72) nextY--; // up
      if (key == 80) nextY++; // down
      if (key == 75) nextX--; // left
      if (key == 77) nextX++; // right
    } else if (key == 'r' || key == 'R') {
      rewind = true;
    } else if (key == 'q' || key == 'Q') {
      break;
    }

    char target = grid[nextY][nextX];
    if ((nextX != playerX || nextY != playerY) && target != '#' &&
        !(target == '=' && !gate_open)) {
      playerX = nextX;
      playerY = nextY;

      if (loopNum < MAX_ECHOES && moveNum < MAX_MOVES) {
        echoX[loopNum][moveNum] = playerX;
        echoY[loopNum][moveNum] = playerY;
        moveNum++;
        moveAllGuards();
      }
    }

    if (rewind || moveNum >= MAX_MOVES) {
      if (loopNum < MAX_ECHOES - 1) {
        echoLen[loopNum] = moveNum;
        loopNum++;
      }
      playRewindSound();
      resetGuards();
      playerX = startX;
      playerY = startY;
      moveNum = 0;
      has_key = false;
      grid[KEY_Y][KEY_X] = 'K';
    }

    // Gate opens if YOU or ANY past Echo stands on 'P'
    bool player_on_plate = (grid[playerY][playerX] == 'P');
    bool was_gate_open = gate_open;
    gate_open = player_on_plate;
    for (int e = 0; e < loopNum; e++) {
      if (echoLen[e] == 0)
        continue;
      int idx = (moveNum < echoLen[e]) ? moveNum : echoLen[e] - 1;
      if (grid[echoY[e][idx]][echoX[e][idx]] == 'P') {
        gate_open = true;
      }
    }
    if (!was_gate_open && gate_open) {
      playGateSound();
    }

    if (grid[playerY][playerX] == 'K') {
      has_key = true;
      playKeySound();
      grid[playerY][playerX] = ' ';
    }

    if (isGuardAt(playerX, playerY) || inAnyGuardBeam(playerX, playerY)) {
      draw_frame(playerX, playerY, gate_open, has_key, loopNum, moveNum);
      setColor(12);
      cout << "\n *** CAUGHT BY GUARD! REWINDING... ***\n" << flush;
      setColor(7);
      playCaughtSound();
      Sleep(900);
      playerX = startX;
      playerY = startY;
      moveNum = 0;
      has_key = false;
      grid[KEY_Y][KEY_X] = 'K';
      resetGuards();
    }

    if (grid[playerY][playerX] == 'X' && has_key) {
      draw_frame(playerX, playerY, gate_open, has_key, loopNum, moveNum);
      showCursor();
      setColor(10);
      cout << "\n *** LEVEL COMPLETE! ***\n";
      setColor(7);
      playVictorySound();
      cout << " Enter your name (one word): ";
      string name;
      cin >> name;
      saveScore(name, loopNum + 1, moveNum);
      cout << " Score saved to scores.txt! Press any key..." << flush;
      getch();
      break;
    }
  }
}


int main() {
  while (true) {
    
    int choice = showMenu();

    if (choice == 1) {
      play_game();
    } else if (choice == 2) {
      showInstructions();
    } else if (choice == 3) {
      showLeaderboard();
    } else if (choice == 4) {
      break;
    }
  }

  showCursor();
  return 0;
}