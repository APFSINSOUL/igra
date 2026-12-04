#include <conio.h>
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

struct Poziciya {
    int stroka;
    int stolbec;
};

bool operator==(Poziciya levaya, Poziciya pravaya) {
    return levaya.stroka == pravaya.stroka && levaya.stolbec == pravaya.stolbec;
}

bool ryadom(Poziciya levaya, Poziciya pravaya) {
    return levaya == Poziciya{pravaya.stroka - 1, pravaya.stolbec} ||
           levaya == Poziciya{pravaya.stroka + 1, pravaya.stolbec} ||
           levaya == Poziciya{pravaya.stroka, pravaya.stolbec - 1} ||
           levaya == Poziciya{pravaya.stroka, pravaya.stolbec + 1};
}

class Uroven {
public:
    Uroven(const vector<string>& kletki) : kletki_(kletki) {}

    char simvolV(Poziciya poziciya) const {
        return kletki_[poziciya.stroka][poziciya.stolbec];
    }

    void ochistitKletku(Poziciya poziciya) {
        kletki_[poziciya.stroka][poziciya.stolbec] = '.';
    }

    void otkrytVyhod() {
        kletki_[5][18] = '>';
    }

    bool mozhnoVoyti(Poziciya poziciya) const {
        return poziciya.stroka >= 0 &&
               poziciya.stroka < static_cast<int>(kletki_.size()) &&
               poziciya.stolbec >= 0 &&
               poziciya.stolbec < static_cast<int>(kletki_[poziciya.stroka].size()) &&
               simvolV(poziciya) != '#' && simvolV(poziciya) != 'X';
    }

    void narisovat(Poziciya igrok, const vector<Poziciya>& vragi,
              ostream& vyvod) const {
        for (int stroka = 0; stroka < static_cast<int>(kletki_.size()); ++stroka) {
            string strokaKarty = kletki_[stroka];
            for (Poziciya vrag : vragi) {
                if (stroka == vrag.stroka) {
                    strokaKarty[vrag.stolbec] = 'E';
                }
            }
            if (stroka == igrok.stroka) {
                strokaKarty[igrok.stolbec] = '@';
            }
            vyvod << strokaKarty << '\n';
        }
    }

private:
    vector<string> kletki_;
};

class Personazh {
public:
    Personazh(Poziciya poziciya, int zdorovie)
        : poziciya_(poziciya), zdorovie_(zdorovie) {}

    Poziciya poziciya() const {
        return poziciya_;
    }

    int zdorovie() const {
        return zdorovie_;
    }

    bool zhiv() const {
        return zdorovie_ > 0;
    }

    void postavitV(Poziciya poziciya) {
        poziciya_ = poziciya;
    }

    void poluchitUron(int uron) {
        zdorovie_ -= uron;
        if (zdorovie_ < 0) {
            zdorovie_ = 0;
        }
    }

    bool dvigatsya(Poziciya napravlenie, const Uroven& uroven, const vector<Poziciya>& zanyatyeKletki) {
        const Poziciya novayaPoziciya{
            poziciya_.stroka + napravlenie.stroka,
            poziciya_.stolbec + napravlenie.stolbec,
        };
        if (uroven.mozhnoVoyti(novayaPoziciya) && find(zanyatyeKletki.begin(), zanyatyeKletki.end(), novayaPoziciya) == zanyatyeKletki.end()) {
            poziciya_ = novayaPoziciya;
            return true;
        }
        return false;
    }

protected:
    void lechit(int skolko, int maksimumZdoroviya) {
        zdorovie_ = min(zdorovie_ + skolko, maksimumZdoroviya);
    }

private:
    Poziciya poziciya_;
    int zdorovie_;
};

class Igrok : public Personazh {
public:
    static constexpr int maksimumZdoroviya = 10;

    Igrok() : Personazh({1, 1}, maksimumZdoroviya) {}

    void vzyatAptechku() {
        lechit(4, maksimumZdoroviya);
    }
};

class Vrag : public Personazh {
public:
    explicit Vrag(Poziciya poziciya) : Personazh(poziciya, 4) {}
    virtual ~Vrag() = default;
    virtual void sdelatHod(const Uroven& uroven, Igrok& igrok, const vector<Poziciya>& zanyatyeKletki) = 0;
};

class Presledovatel : public Vrag {
public:
    explicit Presledovatel(Poziciya poziciya) : Vrag(poziciya) {}
    void sdelatHod(const Uroven& uroven, Igrok& igrok, const vector<Poziciya>& zanyatyeKletki) override {
        const Poziciya tekushaya = poziciya();
        const Poziciya cel = igrok.poziciya();
        if (ryadom(tekushaya, cel)) {
            igrok.poluchitUron(1);
            return;
        }

        const int raznicaStrok = cel.stroka - tekushaya.stroka;
        const int raznicaStolbcov = cel.stolbec - tekushaya.stolbec;
        if (raznicaStolbcov != 0 &&
            dvigatsya({0, raznicaStolbcov > 0 ? 1 : -1}, uroven, zanyatyeKletki)) {
            return;
        }
        if (raznicaStrok != 0) {
            dvigatsya({raznicaStrok > 0 ? 1 : -1, 0}, uroven, zanyatyeKletki);
        }
    }
};

class Igra {
public:
    void zapustit() {
        const HANDLE vyvod = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD rezhim = 0;
        const bool nastroiliKonsol = GetConsoleMode(vyvod, &rezhim) &&
            SetConsoleMode(vyvod, rezhim | ENABLE_PROCESSED_OUTPUT |
                                       ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        const char* terminal = getenv("TERM_PROGRAM");
        obnovlyatNaMeste_ = nastroiliKonsol ||
            (terminal && string(terminal) == "vscode");
        if (obnovlyatNaMeste_) {
            cout << "\x1b[?1049h\x1b[?25l";
        }

        const char* rezultat = igrat();
        if (obnovlyatNaMeste_) {
            cout << "\x1b[?25h\x1b[?1049l" << flush;
        }
        if (nastroiliKonsol) {
            SetConsoleMode(vyvod, rezhim);
        }
        cout << rezultat;
    }

private:
    const char* igrat() {
        rasstavitVragov();
        narisovat();
        ULONGLONG vremyaHoda = GetTickCount64();
        while (igrok_.zhiv()) {
            if (!_kbhit()) {
                if (GetTickCount64() - vremyaHoda >= 1000) {
                    for (const Vrag& vrag : vragi_) {
                        if (vrag.zhiv() && ryadom(igrok_.poziciya(), vrag.poziciya())) {
                            igrok_.poluchitUron(1);
                            if (!igrok_.zhiv()) {
                                break;
                            }
                        }
                    }
                    vremyaHoda = GetTickCount64();
                    narisovat();
                }
                Sleep(20);
                continue;
            }
            const int klavisha = _getch();
            bool hodSdelan = true;
            switch (klavisha) {
                case 0:
                case 224:
                    _getch();
                    continue;
                case 'q': case 'Q': case 27:
                    return "";
                case 'w': case 'W':
                    hodSdelan = igrok_.dvigatsya({-1, 0}, uroven(), poziciiVragov());
                    break;
                case 's': case 'S':
                    hodSdelan = igrok_.dvigatsya({1, 0}, uroven(), poziciiVragov());
                    break;
                case 'a': case 'A':
                    hodSdelan = igrok_.dvigatsya({0, -1}, uroven(), poziciiVragov());
                    break;
                case 'd': case 'D':
                    hodSdelan = igrok_.dvigatsya({0, 1}, uroven(), poziciiVragov());
                    break;
                case ' ':
                    for (Vrag& vrag : vragi_) {
                        if (vrag.zhiv() && ryadom(igrok_.poziciya(), vrag.poziciya())) {
                            vrag.poluchitUron(2);
                            break;
                        }
                    }
                    break;
                default:
                    continue;
            }
            if (!hodSdelan) {
                continue;
            }
            const Poziciya poziciya = igrok_.poziciya();
            switch (uroven().simvolV(poziciya)) {
                case 'K':
                    uroven().ochistitKletku(poziciya);
                    uroven().otkrytVyhod();
                    break;
                case '+':
                    if (igrok_.zdorovie() < Igrok::maksimumZdoroviya) {
                        igrok_.vzyatAptechku();
                        uroven().ochistitKletku(poziciya);
                    }
                    break;
                case '>':
                    if (etazh_ + 1 == urovni_.size()) {
                        return "You win! All seven floors cleared.\n";
                    }
                    ++etazh_;
                    igrok_.postavitV({1, 1});
                    rasstavitVragov();
                    vremyaHoda = GetTickCount64();
                    narisovat();
                    continue;
            }
            for (Vrag& vrag : vragi_) {
                if (!igrok_.zhiv()) {
                    break;
                }
                if (vrag.zhiv()) {
                    vector<Poziciya> zanyatyeKletki = poziciiVragov();
                    zanyatyeKletki.push_back(igrok_.poziciya());
                    vrag.sdelatHod(uroven(), igrok_, zanyatyeKletki);
                }
            }
            vremyaHoda = GetTickCount64();
            narisovat();
        }
        return "Game over.\n";
    }

    void rasstavitVragov() {
        vragi_ = {Presledovatel({1, 6}), Presledovatel({5, 16})};
    }

    vector<Poziciya> poziciiVragov() const {
        vector<Poziciya> pozicii;
        for (const Vrag& vrag : vragi_) {
            if (vrag.zhiv()) {
                pozicii.push_back(vrag.poziciya());
            }
        }
        return pozicii;
    }

    Uroven& uroven() {
        return urovni_[etazh_];
    }

    void narisovat() {

        if (obnovlyatNaMeste_) {
            cout << "\x1b[H\x1b[J";
        } else {
            const HANDLE vyvod = GetStdHandle(STD_OUTPUT_HANDLE);
            CONSOLE_SCREEN_BUFFER_INFO ekran{};
            if (GetConsoleScreenBufferInfo(vyvod, &ekran)) {
                const COORD nachalo{0, ekran.srWindow.Top};
                const DWORD razmer = ekran.dwSize.X *
                    (ekran.srWindow.Bottom - ekran.srWindow.Top + 1);
                DWORD zapisano = 0;
                FillConsoleOutputCharacterA(vyvod, ' ', razmer, nachalo, &zapisano);
                SetConsoleCursorPosition(vyvod, nachalo);
            }
        }
        uroven().narisovat(igrok_.poziciya(), poziciiVragov(), cout);
        cout << "Floor " << etazh_ + 1 << '/' << urovni_.size()
                  << " | HP " << (igrok_.zdorovie() < 10 ? " " : "") << igrok_.zdorovie()
                  << '/' << Igrok::maksimumZdoroviya << " | Enemies " << poziciiVragov().size() << "\n"
                  << "WASD - move | Space - attack | Q or Esc - quit\n"
                  << "K - key | + - medkit | X - locked exit | > - open exit\n" << flush;
    }

    vector<Uroven> urovni_{
        Uroven({"####################",
               "#..................#",
               "#..####......####..#",
               "#....+...#.........#",
               "#........#..#####..#",
               "#..K..............X#",
               "####################"}),
        Uroven({"####################",
               "#..........#.......#",
               "#..#####...#....K..#",
               "#......#...#.......#",
               "#..+...#...........#",
               "#.................X#",
               "####################"}),
        Uroven({"####################",
               "#..................#",
               "#.#######..######..#",
               "#....+......#..K...#",
               "#..######...#......#",
               "#.................X#",
               "####################"}),
        Uroven({"####################",
               "#..................#",
               "#..###.#####..###..#",
               "#..#K..#......#....#",
               "#..#...#..+...#....#",
               "#.................X#",
               "####################"}),
        Uroven({"####################",
               "#.........#........#",
               "#.######..#..####..#",
               "#.#K..+...#......#.#",
               "#.#.......#####..#.#",
               "#.................X#",
               "####################"}),
        Uroven({"####################",
               "#..................#",
               "#..###..####..###..#",
               "#..#.......#....#..#",
               "#..#.#####.#.K..#..#",
               "#.......+.........X#",
               "####################"}),
        Uroven({"####################",
               "#..................#",
               "#.#####.######.###.#",
               "#.+...#......#...#.#",
               "#.###.####...#K..#.#",
               "#.................X#",
               "####################"}),
    };
    size_t etazh_ = 0;
    Igrok igrok_;
    vector<Presledovatel> vragi_;
    bool obnovlyatNaMeste_ = false;
};

int main() {
    Igra igra;
    igra.zapustit();
    return 0;
}
