#include <iostream>
#include <conio.h>
#include <windows.h>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <algorithm>
#include <deque>
#include <fstream>
#include <tuple>

using namespace std;

enum Direction { STOP = 0, LEFT, RIGHT, UP, DOWN };

void setCursorPosition(int x, int y) {
    COORD coord = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

class Food {
public:
    int x, y;
    Food(int width, int height, const vector<pair<int, int>>& forbidden) {
        respawn(width, height, forbidden);
    }
    void respawn(int width, int height, const vector<pair<int, int>>& forbidden) {
        do {
            x = rand() % (width - 2) + 1;
            y = rand() % (height - 2) + 1;
        } while (find(forbidden.begin(), forbidden.end(), make_pair(x, y)) != forbidden.end());
    }
};

class Hurdle {
public:
    vector<pair<int, int>> positions;
    void generate(int width, int height, int count) {
        positions.clear();
        while ((int)positions.size() < count) {
            int x = rand() % (width - 2) + 1;
            int y = rand() % (height - 2) + 1;
            pair<int, int> pos = { x, y };
            if (find(positions.begin(), positions.end(), pos) == positions.end() && !(x == width / 2 && y == height / 2)) {
                positions.push_back(pos);
            }
        }
    }
    bool isHurdle(int x, int y) {
        return find(positions.begin(), positions.end(), make_pair(x, y)) != positions.end();
    }
};

class Snake {
public:
    deque<pair<int, int>> body;
    Direction dir;

    Snake(int startX, int startY) : dir(STOP) {
        body.push_front({ startX, startY });
    }

    void move() {
        pair<int, int> newHead = body.front();
        switch (dir) {
            case LEFT:  newHead.first--; break;
            case RIGHT: newHead.first++; break;
            case UP:    newHead.second--; break;
            case DOWN:  newHead.second++; break;
            default: return;
        }
        body.push_front(newHead);
        body.pop_back();
    }

    void grow() {
        body.push_back(body.back());
    }

    bool checkCollision(int width, int height) {
        if (body.front().first <= 0 || body.front().second <= 0 || body.front().first >= width || body.front().second >= height)
            return true;
        for (size_t i = 1; i < body.size(); ++i) {
            if (body.front() == body[i]) return true;
        }
        return false;
    }

    bool isOnPosition(int x, int y) {
        for (auto& segment : body) {
            if (segment.first == x && segment.second == y) return true;
        }
        return false;
    }
};

class SnakeGame {
private:
    const int width = 25;
    const int height = 25;
    Snake* snake;
    vector<Food*> foods;
    Hurdle hurdles;
    int score;
    bool gameOver;
    vector<tuple<int, int, int>> results;

public:
    SnakeGame() {
        srand(time(0));
        runGame();
    }

    ~SnakeGame() {
        delete snake;
        for (auto& f : foods) delete f;
    }

    void hideCursor() {
        HANDLE consoleHandle = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_CURSOR_INFO info;
        info.dwSize = 100;
        info.bVisible = FALSE;
        SetConsoleCursorInfo(consoleHandle, &info);
    }

    void draw(int round, int timeLeft) {
        setCursorPosition(0, 0);
        for (int i = 0; i <= height; ++i) {
            for (int j = 0; j <= width; ++j) {
                if (i == 0 || i == height || j == 0 || j == width) cout << "#";
                else if (snake->isOnPosition(j, i)) cout << "O";
                else if (isFood(j, i)) cout << "F";
                else if (hurdles.isHurdle(j, i)) cout << "X";
                else cout << " ";
            }
            cout << endl;
        }
        cout << "Round: " << round << " | Score: " << score << " | Time left: " << timeLeft << "s\n";
    }

    bool isFood(int x, int y) {
        for (auto& f : foods) {
            if (f->x == x && f->y == y) return true;
        }
        return false;
    }

    vector<pair<int, int>> getForbiddenPositions() {
        vector<pair<int, int>> forbidden(snake->body.begin(), snake->body.end());
        forbidden.insert(forbidden.end(), hurdles.positions.begin(), hurdles.positions.end());
        for (auto& f : foods) forbidden.emplace_back(f->x, f->y);
        return forbidden;
    }

    void logic() {
        for (auto& f : foods) {
            if (snake->body.front().first == f->x && snake->body.front().second == f->y) {
                score += 10;
                f->respawn(width, height, getForbiddenPositions());
                snake->grow();
            }
        }
    }

    void runGame() {
        int totalRounds, roundTime;
        cout << "Enter number of rounds: ";
        cin >> totalRounds;

        cout << "Enter time (in seconds) for each round: ";
        cin >> roundTime;

        for (int round = 1; round <= totalRounds; ++round) {
            system("cls");
            score = 0;
            gameOver = false;

            snake = new Snake(width / 2, height / 2);
            hurdles.generate(width, height, round);

            for (auto& f : foods) delete f;
            foods.clear();

            int foodCount = rand() % 2 + 1;
            for (int i = 0; i < foodCount; ++i)
                foods.push_back(new Food(width, height, getForbiddenPositions()));

            hideCursor();
            Direction lastDir = STOP;
            int timeLeft = roundTime;
            time_t startTime = time(0);

            while (!gameOver && timeLeft > 0) {
                draw(round, timeLeft);
                bool moved = false;

                if (_kbhit()) {
                    int key = _getch();
                    if (key == 224) {
                        int arrow = _getch();
                        Direction newDir = lastDir;
                        switch (arrow) {
                            case 72: newDir = UP; break;
                            case 80: newDir = DOWN; break;
                            case 75: newDir = LEFT; break;
                            case 77: newDir = RIGHT; break;
                        }
                        if ((lastDir == UP && newDir == DOWN) ||
                            (lastDir == DOWN && newDir == UP) ||
                            (lastDir == LEFT && newDir == RIGHT) ||
                            (lastDir == RIGHT && newDir == LEFT)) {
                            snake->dir = STOP;
                        } else {
                            snake->dir = newDir;
                            lastDir = newDir;
                            moved = true;
                        }
                    } else if (key == 27) gameOver = true;
                }

                if (moved) {
                    snake->move();
                    if (snake->checkCollision(width, height) || hurdles.isHurdle(snake->body.front().first, snake->body.front().second)) {
                        gameOver = true;
                        break;
                    }
                    logic();
                }

                Sleep(100);
                timeLeft = roundTime - (int)(time(0) - startTime);
            }

            int durationPlayed = roundTime - timeLeft;
            results.push_back(make_tuple(round, max(0, durationPlayed), score));
            delete snake;
        }

        saveResults();
        cout << "\nGame Over. Results saved to C:\\SnakeGame\\game_results.txt\n";
    }

    void saveResults() {
        CreateDirectory("C:\\SnakeGame", NULL);
        ofstream out("C:\\SnakeGame\\game_results.txt");
        out << "Round\t\tTime(s)\t\tScore\n";
        for (auto& result : results) {
            int r = get<0>(result);
            int t = get<1>(result);
            int s = get<2>(result);
            out << r << "\t\t" << t << "\t\t" << s << "\n";
        }
        out.close();
    }
};

int main() {
    SnakeGame game;
    return 0;
}
