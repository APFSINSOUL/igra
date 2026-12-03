#include <conio.h>
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

struct Position {
    int row;
    int column;
};

bool operator==(Position left, Position right) {
    return left.row == right.row && left.column == right.column;
}

bool adjacent(Position left, Position right) {
    return left == Position{right.row - 1, right.column} ||
           left == Position{right.row + 1, right.column} ||
           left == Position{right.row, right.column - 1} ||
           left == Position{right.row, right.column + 1};
}

class Level {
public:
    Level(const vector<string>& tiles) : tiles_(tiles) {}

    char tileAt(Position position) const {
        return tiles_[position.row][position.column];
    }

    void clearTile(Position position) {
        tiles_[position.row][position.column] = '.';
    }

    void unlockExit() {
        tiles_[5][18] = '>';
    }

    bool canEnter(Position position) const {
        return position.row >= 0 &&
               position.row < static_cast<int>(tiles_.size()) &&
               position.column >= 0 &&
               position.column < static_cast<int>(tiles_[position.row].size()) &&
               tileAt(position) != '#' && tileAt(position) != 'X';
    }

    void draw(Position player, Position enemy, bool enemyAlive,
              ostream& output) const {
        for (int row = 0; row < static_cast<int>(tiles_.size()); ++row) {
            string line = tiles_[row];
            if (enemyAlive && row == enemy.row) {
                line[enemy.column] = 'E';
            }
            if (row == player.row) {
                line[player.column] = '@';
            }
            output << line << '\n';
        }
    }

private:
    vector<string> tiles_;
};

class Character {
public:
    Character(Position position, int health)
        : position_(position), health_(health) {}

    Position position() const {
        return position_;
    }

    int health() const {
        return health_;
    }

    bool alive() const {
        return health_ > 0;
    }

    void placeAt(Position position) {
        position_ = position;
    }

    void takeDamage(int damage) {
        health_ -= damage;
        if (health_ < 0) {
            health_ = 0;
        }
    }

    bool move(Position direction, const Level& level, const Character& other) {
        const Position next{
            position_.row + direction.row,
            position_.column + direction.column,
        };
        if (level.canEnter(next) && !(other.alive() && next == other.position())) {
            position_ = next;
            return true;
        }
        return false;
    }

protected:
    void heal(int amount, int maxHealth) {
        health_ = min(health_ + amount, maxHealth);
    }

private:
    Position position_;
    int health_;
};

class Player : public Character {
public:
    static constexpr int maxHealth = 10;

    Player() : Character({1, 1}, maxHealth) {}

    void useMedkit() {
        heal(4, maxHealth);
    }
};

class Enemy : public Character {
public:
    Enemy() : Character({1, 6}, 4) {}
    virtual ~Enemy() = default;
    virtual void takeTurn(const Level& level, Player& player) = 0;
};

class Chaser : public Enemy {
public:
    void takeTurn(const Level& level, Player& player) override {
        const Position current = position();
        const Position target = player.position();
        if (adjacent(current, target)) {
            player.takeDamage(1);
            return;
        }

        const int rowDifference = target.row - current.row;
        const int columnDifference = target.column - current.column;
        if (columnDifference != 0 &&
            move({0, columnDifference > 0 ? 1 : -1}, level, player)) {
            return;
        }
        if (rowDifference != 0) {
            move({rowDifference > 0 ? 1 : -1, 0}, level, player);
        }
    }
};

class Game {
public:
    void run() {
        const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        redrawInPlace_ = GetConsoleMode(output, &mode) &&
                         SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

        draw();
        while (player_.alive()) {
            const int key = _getch();
            bool turnSpent = true;
            switch (key) {
                case 0:
                case 224:
                    _getch();
                    continue;
                case 'q': case 'Q': case 27:
                    return;
                case 'w': case 'W':
                    turnSpent = player_.move({-1, 0}, level(), enemy_);
                    break;
                case 's': case 'S':
                    turnSpent = player_.move({1, 0}, level(), enemy_);
                    break;
                case 'a': case 'A':
                    turnSpent = player_.move({0, -1}, level(), enemy_);
                    break;
                case 'd': case 'D':
                    turnSpent = player_.move({0, 1}, level(), enemy_);
                    break;
                case ' ':
                    if (enemy_.alive() && adjacent(player_.position(), enemy_.position())) {
                        enemy_.takeDamage(2);
                    }
                    break;
                default:
                    continue;
            }
            if (!turnSpent) {
                continue;
            }
            const Position position = player_.position();
            switch (level().tileAt(position)) {
                case 'K':
                    level().clearTile(position);
                    level().unlockExit();
                    break;
                case '+':
                    if (player_.health() < Player::maxHealth) {
                        player_.useMedkit();
                        level().clearTile(position);
                    }
                    break;
                case '>':
                    if (floor_ + 1 == levels_.size()) {
                        cout << "You win! All seven floors cleared.\n";
                        return;
                    }
                    ++floor_;
                    player_.placeAt({1, 1});
                    enemy_ = Chaser{};
                    draw();
                    continue;
            }
            if (enemy_.alive()) {
                Enemy& opponent = enemy_;
                opponent.takeTurn(level(), player_);
            }
            draw();
        }
        cout << "Game over.\n";
    }

private:
    Level& level() {
        return levels_[floor_];
    }

    void draw() {

        if (redrawInPlace_ && hasDrawn_) {
            cout << "\x1b[10A";
        }
        level().draw(player_.position(), enemy_.position(), enemy_.alive(), cout);
        cout << "Floor " << floor_ + 1 << '/' << levels_.size()
                  << " | HP " << (player_.health() < 10 ? " " : "") << player_.health()
                  << '/' << Player::maxHealth << " | Enemy HP " << enemy_.health() << "/4\n"
                  << "WASD - move | Space - attack | Q or Esc - quit\n"
                  << "K - key | + - medkit | X - locked exit | > - open exit\n" << flush;
        hasDrawn_ = true;
    }

    vector<Level> levels_{
        Level({"####################",
               "#..................#",
               "#..####......####..#",
               "#....+...#.........#",
               "#........#..#####..#",
               "#..K..............X#",
               "####################"}),
        Level({"####################",
               "#..........#.......#",
               "#..#####...#....K..#",
               "#......#...#.......#",
               "#..+...#...........#",
               "#.................X#",
               "####################"}),
        Level({"####################",
               "#..................#",
               "#.#######..######..#",
               "#....+......#..K...#",
               "#..######...#......#",
               "#.................X#",
               "####################"}),
        Level({"####################",
               "#..................#",
               "#..###.#####..###..#",
               "#..#K..#......#....#",
               "#..#...#..+...#....#",
               "#.................X#",
               "####################"}),
        Level({"####################",
               "#.........#........#",
               "#.######..#..####..#",
               "#.#K..+...#......#.#",
               "#.#.......#####..#.#",
               "#.................X#",
               "####################"}),
        Level({"####################",
               "#..................#",
               "#..###..####..###..#",
               "#..#.......#....#..#",
               "#..#.#####.#.K..#..#",
               "#.......+.........X#",
               "####################"}),
        Level({"####################",
               "#..................#",
               "#.#####.######.###.#",
               "#.+...#......#...#.#",
               "#.###.####...#K..#.#",
               "#.................X#",
               "####################"}),
    };
    size_t floor_ = 0;
    Player player_;
    Chaser enemy_;
    bool hasDrawn_ = false;
    bool redrawInPlace_ = false;
};

int main() {
    Game game;
    game.run();
    return 0;
}
