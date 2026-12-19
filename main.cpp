#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>

using namespace std;

class Oruzhie {
public:
    virtual ~Oruzhie() = default;
    virtual int uron() const = 0;
    virtual int dalnost() const = 0;
};

class Mech : public Oruzhie {
public:
    int uron() const override { return 2; }
    int dalnost() const override { return 1; }
};

class Luk : public Oruzhie {
public:
    int uron() const override { return 1; }
    int dalnost() const override { return 5; }
};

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
    Igrok() : Personazh({1, 1}, 10) {}

    int uroven() const { return uroven_; }
    int maksimumZdoroviya() const { return 9 + uroven_; }
    int bonusUrona() const { return uroven_ - 1; }

    void povysitUroven() {
        ++uroven_;
        lechit(1, maksimumZdoroviya());
    }

    void vzyatAptechku() {
        lechit(4, maksimumZdoroviya());
    }

private:
    int uroven_ = 1;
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
        if (*rezultat != '\0') {
            cout << rezultat;
            DWORD rezhimVvoda = 0;
            if (GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &rezhimVvoda)) {
                cout << "Press Enter to close." << flush;
                string stroka;
                getline(cin, stroka);
            }
        }
    }

private:
    const char* igrat() {
        const HANDLE vvod = GetStdHandle(STD_INPUT_HANDLE);
        DWORD rezhimVvoda = 0;
        if (!GetConsoleMode(vvod, &rezhimVvoda)) {
            return "Keyboard input requires a Windows console.\n";
        }
        rasstavitVragov();
        narisovat();
        ULONGLONG vremyaHoda = GetTickCount64();
        while (igrok_.zhiv()) {
            DWORD sobytiya = 0;
            if (!GetNumberOfConsoleInputEvents(vvod, &sobytiya)) {
                return "Could not read console input.\n";
            }
            if (sobytiya == 0) {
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
            INPUT_RECORD sobytie{};
            DWORD prochitano = 0;
            if (!ReadConsoleInputW(vvod, &sobytie, 1, &prochitano)) {
                return "Could not read console input.\n";
            }
            if (prochitano == 0 || sobytie.EventType != KEY_EVENT ||
                !sobytie.Event.KeyEvent.bKeyDown) {
                continue;
            }
            const WORD klavisha = sobytie.Event.KeyEvent.wVirtualKeyCode;
            bool hodSdelan = true;
            soobshenie_ = "";
            switch (klavisha) {
                case 'Q': case VK_ESCAPE:
                    return "";
                case 'W':
                    hodSdelan = igrok_.dvigatsya({-1, 0}, uroven(), poziciiVragov());
                    break;
                case 'S':
                    hodSdelan = igrok_.dvigatsya({1, 0}, uroven(), poziciiVragov());
                    break;
                case 'A':
                    hodSdelan = igrok_.dvigatsya({0, -1}, uroven(), poziciiVragov());
                    break;
                case 'D':
                    hodSdelan = igrok_.dvigatsya({0, 1}, uroven(), poziciiVragov());
                    break;
                case VK_SPACE:
                    atakovat(mech_);
                    break;
                case 'F':
                    soobshenie_ = atakovat(luk_) ? "Bow: arrow hit!" :
                                                  "Bow: no clear target in range.";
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
                    if (igrok_.zdorovie() < igrok_.maksimumZdoroviya()) {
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
        return "You lost!\n";
    }

    bool atakovat(const Oruzhie& oruzhie) {
        const Poziciya start = igrok_.poziciya();
        Vrag* cel = nullptr;
        int blizhayshayaDalnost = oruzhie.dalnost() + 1;
        for (Vrag& vrag : vragi_) {
            const Poziciya poziciya = vrag.poziciya();
            const int stroki = poziciya.stroka - start.stroka;
            const int stolbcy = poziciya.stolbec - start.stolbec;
            const int dalnost = abs(stroki) + abs(stolbcy);
            if (!vrag.zhiv() || (stroki != 0 && stolbcy != 0) ||
                dalnost == 0 || dalnost >= blizhayshayaDalnost) {
                continue;
            }

            const Poziciya shag{stroki / dalnost, stolbcy / dalnost};
            int kletka = 1;
            while (kletka < dalnost &&
                   uroven().mozhnoVoyti({start.stroka + kletka * shag.stroka,
                                        start.stolbec + kletka * shag.stolbec})) {
                ++kletka;
            }
            if (kletka == dalnost) {
                cel = &vrag;
                blizhayshayaDalnost = dalnost;
            }
        }
        if (cel == nullptr) {
            return false;
        }
        cel->poluchitUron(oruzhie.uron() + igrok_.bonusUrona());
        if (!cel->zhiv()) {
            igrok_.povysitUroven();
        }
        return true;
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
            cout << "\x1b[2J\x1b[H";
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
        ostringstream kadr;
        uroven().narisovat(igrok_.poziciya(), poziciiVragov(), kadr);
        kadr << "Floor " << etazh_ + 1 << '/' << urovni_.size()
                  << " | HP " << (igrok_.zdorovie() < 10 ? " " : "") << igrok_.zdorovie()
                  << '/' << igrok_.maksimumZdoroviya() << " | Enemies " << poziciiVragov().size() << "\n"
                  << "Level " << igrok_.uroven() << " | Damage bonus +" << igrok_.bonusUrona() << '\n'
                  << "WASD - move | Space - sword | F - bow | Q or Esc - quit\n"
                  << "K - key | + - medkit | X - locked exit | > - open exit\n"
                  << soobshenie_;
        cout << kadr.str() << flush;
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
    Mech mech_;
    Luk luk_;
    const char* soobshenie_ = "";
    vector<Presledovatel> vragi_;
    bool obnovlyatNaMeste_ = false;
};

int main() {
    Igra igra;
    igra.zapustit();
    return 0;
}
