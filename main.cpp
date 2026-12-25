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
    Uroven(const vector<string>& kletki) : _kletki(kletki) {}

    char simvolV(Poziciya poziciya) const {
        return _kletki[poziciya.stroka][poziciya.stolbec];
    }

    void ochistitKletku(Poziciya poziciya) {
        _kletki[poziciya.stroka][poziciya.stolbec] = '.';
    }

    void otkrytVyhod() {
        _kletki[5][18] = '>';
    }

    bool mozhnoVoyti(Poziciya poziciya) const {
        return poziciya.stroka >= 0 &&
               poziciya.stroka < static_cast<int>(_kletki.size()) &&
               poziciya.stolbec >= 0 &&
               poziciya.stolbec < static_cast<int>(_kletki[poziciya.stroka].size()) &&
               simvolV(poziciya) != '#' && simvolV(poziciya) != 'X';
    }

    void narisovat(Poziciya igrok, const vector<Poziciya>& vragi,
              ostream& vyvod) const {
        for (int stroka = 0; stroka < static_cast<int>(_kletki.size()); ++stroka) {
            string strokaKarty = _kletki[stroka];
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
    vector<string> _kletki;
};

class Personazh {
public:
    Personazh(Poziciya poziciya, int zdorovie)
        : _poziciya(poziciya), _zdorovie(zdorovie) {}

    Poziciya poziciya() const {
        return _poziciya;
    }

    int zdorovie() const {
        return _zdorovie;
    }

    bool zhiv() const {
        return _zdorovie > 0;
    }

    void postavitV(Poziciya poziciya) {
        _poziciya = poziciya;
    }

    void poluchitUron(int uron) {
        _zdorovie -= uron;
        if (_zdorovie < 0) {
            _zdorovie = 0;
        }
    }

    bool dvigatsya(Poziciya napravlenie, const Uroven& uroven, const vector<Poziciya>& zanyatyeKletki) {
        const Poziciya novayaPoziciya{
            _poziciya.stroka + napravlenie.stroka,
            _poziciya.stolbec + napravlenie.stolbec,
        };
        if (uroven.mozhnoVoyti(novayaPoziciya) && find(zanyatyeKletki.begin(), zanyatyeKletki.end(), novayaPoziciya) == zanyatyeKletki.end()) {
            _poziciya = novayaPoziciya;
            return true;
        }
        return false;
    }

protected:
    void lechit(int skolko, int maksimumZdoroviya) {
        _zdorovie = min(_zdorovie + skolko, maksimumZdoroviya);
    }

private:
    Poziciya _poziciya;
    int _zdorovie;
};

class Igrok : public Personazh {
public:
    Igrok() : Personazh({1, 1}, 10) {}

    int uroven() const { return _uroven; }
    int maksimumZdoroviya() const { return 9 + _uroven; }
    int bonusUrona() const { return _uroven - 1; }

    bool zaschitatPobedu() {
        ++_pobedyDoUrovnya;
        if (_pobedyDoUrovnya < 2) {
            return false;
        }
        _pobedyDoUrovnya = 0;
        ++_uroven;
        lechit(1, maksimumZdoroviya());
        return true;
    }

    void vzyatAptechku() {
        lechit(4, maksimumZdoroviya());
    }

private:
    int _uroven = 1;
    int _pobedyDoUrovnya = 0;
};

class Vrag : public Personazh {
public:
    Vrag(Poziciya poziciya, int urovenIgroka)
        : Personazh(poziciya, maksimumZdoroviya(urovenIgroka)) {}
    virtual ~Vrag() = default;
    virtual void sdelatHod(const Uroven& uroven, Igrok& igrok, const vector<Poziciya>& zanyatyeKletki) = 0;

    void usilit(int urovenIgroka) {
        if (zhiv()) {
            lechit(1, maksimumZdoroviya(urovenIgroka));
        }
    }

private:
    static int maksimumZdoroviya(int urovenIgroka) {
        return 5 + (urovenIgroka - 1);
    }
};

class Presledovatel : public Vrag {
public:
    using Vrag::Vrag;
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
        _obnovlyatNaMeste = nastroiliKonsol ||
            (terminal && string(terminal) == "vscode");
        if (_obnovlyatNaMeste) {
            cout << "\x1b[?1049h\x1b[?25l";
        }

        const char* rezultat = igrat();
        if (_obnovlyatNaMeste) {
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
        while (_igrok.zhiv()) {
            DWORD sobytiya = 0;
            if (!GetNumberOfConsoleInputEvents(vvod, &sobytiya)) {
                return "Could not read console input.\n";
            }
            if (sobytiya == 0) {
                if (GetTickCount64() - vremyaHoda >= 1000) {
                    for (const Vrag& vrag : _vragi) {
                        if (vrag.zhiv() && ryadom(_igrok.poziciya(), vrag.poziciya())) {
                            _igrok.poluchitUron(1);
                            if (!_igrok.zhiv()) {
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
            _soobshenie = "";
            switch (klavisha) {
                case 'Q': case VK_ESCAPE:
                    return "";
                case 'W':
                    hodSdelan = _igrok.dvigatsya({-1, 0}, uroven(), poziciiVragov());
                    break;
                case 'S':
                    hodSdelan = _igrok.dvigatsya({1, 0}, uroven(), poziciiVragov());
                    break;
                case 'A':
                    hodSdelan = _igrok.dvigatsya({0, -1}, uroven(), poziciiVragov());
                    break;
                case 'D':
                    hodSdelan = _igrok.dvigatsya({0, 1}, uroven(), poziciiVragov());
                    break;
                case VK_SPACE:
                    atakovat(_mech);
                    break;
                case 'F':
                    _soobshenie = atakovat(_luk) ? "Bow: arrow hit!" :
                                                  "Bow: no clear target in range.";
                    break;
                default:
                    continue;
            }
            if (!hodSdelan) {
                continue;
            }
            const Poziciya poziciya = _igrok.poziciya();
            switch (uroven().simvolV(poziciya)) {
                case 'K':
                    uroven().ochistitKletku(poziciya);
                    uroven().otkrytVyhod();
                    break;
                case '+':
                    if (_igrok.zdorovie() < _igrok.maksimumZdoroviya()) {
                        _igrok.vzyatAptechku();
                        uroven().ochistitKletku(poziciya);
                    }
                    break;
                case '>':
                    if (_etazh + 1 == _urovni.size()) {
                        return "You win! All seven floors cleared.\n";
                    }
                    ++_etazh;
                    _igrok.postavitV({1, 1});
                    rasstavitVragov();
                    vremyaHoda = GetTickCount64();
                    narisovat();
                    continue;
            }
            for (Vrag& vrag : _vragi) {
                if (!_igrok.zhiv()) {
                    break;
                }
                if (vrag.zhiv()) {
                    vector<Poziciya> zanyatyeKletki = poziciiVragov();
                    zanyatyeKletki.push_back(_igrok.poziciya());
                    vrag.sdelatHod(uroven(), _igrok, zanyatyeKletki);
                }
            }
            vremyaHoda = GetTickCount64();
            narisovat();
        }
        return "You lost!\n";
    }

    bool atakovat(const Oruzhie& oruzhie) {
        const Poziciya start = _igrok.poziciya();
        Vrag* cel = nullptr;
        int blizhayshayaDalnost = oruzhie.dalnost() + 1;
        for (Vrag& vrag : _vragi) {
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
        cel->poluchitUron(oruzhie.uron() + _igrok.bonusUrona());
        if (!cel->zhiv() && _igrok.zaschitatPobedu()) {
            for (Vrag& vrag : _vragi) {
                vrag.usilit(_igrok.uroven());
            }
        }
        return true;
    }

    void rasstavitVragov() {
        _vragi = {Presledovatel({1, 6}, _igrok.uroven()),
                  Presledovatel({5, 16}, _igrok.uroven())};
    }

    vector<Poziciya> poziciiVragov() const {
        vector<Poziciya> pozicii;
        for (const Vrag& vrag : _vragi) {
            if (vrag.zhiv()) {
                pozicii.push_back(vrag.poziciya());
            }
        }
        return pozicii;
    }

    Uroven& uroven() {
        return _urovni[_etazh];
    }

    void narisovat() {

        if (_obnovlyatNaMeste) {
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
        uroven().narisovat(_igrok.poziciya(), poziciiVragov(), kadr);
        kadr << "Floor " << _etazh + 1 << '/' << _urovni.size()
                  << " | HP " << (_igrok.zdorovie() < 10 ? " " : "") << _igrok.zdorovie()
                  << '/' << _igrok.maksimumZdoroviya() << " | Enemies " << poziciiVragov().size() << "\n"
                  << "Level " << _igrok.uroven() << " | Damage bonus +" << _igrok.bonusUrona() << '\n'
                  << "WASD - move | Space - sword | F - bow | Q or Esc - quit\n"
                  << "Sword: damage " << (_mech.uron() + _igrok.bonusUrona())
                  << ", range " << _mech.dalnost()
                  << " | Bow: damage " << (_luk.uron() + _igrok.bonusUrona())
                  << ", range " << _luk.dalnost() << '\n'
                  << _soobshenie;
        cout << kadr.str() << flush;
    }

    vector<Uroven> _urovni{
        Uroven({"####################",
               "#..................#",
               "#..####......####..#",
               "#........#.........#",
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
               "#...........#..K...#",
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
               "#.#K......#......#.#",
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
               "#.....#......#...#.#",
               "#.###.####...#K..#.#",
               "#.................X#",
               "####################"}),
    };
    size_t _etazh = 0;
    Igrok _igrok;
    Mech _mech;
    Luk _luk;
    const char* _soobshenie = "";
    vector<Presledovatel> _vragi;
    bool _obnovlyatNaMeste = false;
};

int main() {
    Igra igra;
    igra.zapustit();
    return 0;
}
