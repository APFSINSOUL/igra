#include <conio.h>
#define NOMINMAX
#include <windows.h>
#include <algorithm>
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

    void narisovat(Poziciya igrok, Poziciya vrag, bool vragZhiv,
              ostream& vyvod) const {
        for (int stroka = 0; stroka < static_cast<int>(kletki_.size()); ++stroka) {
            string strokaKarty = kletki_[stroka];
            if (vragZhiv && stroka == vrag.stroka) {
                strokaKarty[vrag.stolbec] = 'E';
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

    bool dvigatsya(Poziciya napravlenie, const Uroven& uroven, const Personazh& drugoy) {
        const Poziciya novayaPoziciya{
            poziciya_.stroka + napravlenie.stroka,
            poziciya_.stolbec + napravlenie.stolbec,
        };
        if (uroven.mozhnoVoyti(novayaPoziciya) && !(drugoy.zhiv() && novayaPoziciya == drugoy.poziciya())) {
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
    Vrag() : Personazh({1, 6}, 4) {}
    virtual ~Vrag() = default;
    virtual void sdelatHod(const Uroven& uroven, Igrok& igrok) = 0;
};

class Presledovatel : public Vrag {
public:
    void sdelatHod(const Uroven& uroven, Igrok& igrok) override {
        const Poziciya tekushaya = poziciya();
        const Poziciya cel = igrok.poziciya();
        if (ryadom(tekushaya, cel)) {
            igrok.poluchitUron(1);
            return;
        }

        const int raznicaStrok = cel.stroka - tekushaya.stroka;
        const int raznicaStolbcov = cel.stolbec - tekushaya.stolbec;
        if (raznicaStolbcov != 0 &&
            dvigatsya({0, raznicaStolbcov > 0 ? 1 : -1}, uroven, igrok)) {
            return;
        }
        if (raznicaStrok != 0) {
            dvigatsya({raznicaStrok > 0 ? 1 : -1, 0}, uroven, igrok);
        }
    }
};

class Igra {
public:
    void zapustit() {
        const HANDLE vyvod = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD rezhim = 0;
        obnovlyatNaMeste_ = GetConsoleMode(vyvod, &rezhim) &&
                         SetConsoleMode(vyvod, rezhim | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

        narisovat();
        while (igrok_.zhiv()) {
            const int klavisha = _getch();
            bool hodSdelan = true;
            switch (klavisha) {
                case 0:
                case 224:
                    _getch();
                    continue;
                case 'q': case 'Q': case 27:
                    return;
                case 'w': case 'W':
                    hodSdelan = igrok_.dvigatsya({-1, 0}, uroven(), vrag_);
                    break;
                case 's': case 'S':
                    hodSdelan = igrok_.dvigatsya({1, 0}, uroven(), vrag_);
                    break;
                case 'a': case 'A':
                    hodSdelan = igrok_.dvigatsya({0, -1}, uroven(), vrag_);
                    break;
                case 'd': case 'D':
                    hodSdelan = igrok_.dvigatsya({0, 1}, uroven(), vrag_);
                    break;
                case ' ':
                    if (vrag_.zhiv() && ryadom(igrok_.poziciya(), vrag_.poziciya())) {
                        vrag_.poluchitUron(2);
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
                        cout << "You win! All seven floors cleared.\n";
                        return;
                    }
                    ++etazh_;
                    igrok_.postavitV({1, 1});
                    vrag_ = Presledovatel{};
                    narisovat();
                    continue;
            }
            if (vrag_.zhiv()) {
                Vrag& protivnik = vrag_;
                protivnik.sdelatHod(uroven(), igrok_);
            }
            narisovat();
        }
        cout << "Game over.\n";
    }

private:
    Uroven& uroven() {
        return urovni_[etazh_];
    }

    void narisovat() {

        if (obnovlyatNaMeste_ && uzheNarisovano_) {
            cout << "\x1b[10A";
        }
        uroven().narisovat(igrok_.poziciya(), vrag_.poziciya(), vrag_.zhiv(), cout);
        cout << "Floor " << etazh_ + 1 << '/' << urovni_.size()
                  << " | HP " << (igrok_.zdorovie() < 10 ? " " : "") << igrok_.zdorovie()
                  << '/' << Igrok::maksimumZdoroviya << " | Enemy HP " << vrag_.zdorovie() << "/4\n"
                  << "WASD - move | Space - attack | Q or Esc - quit\n"
                  << "K - key | + - medkit | X - locked exit | > - open exit\n" << flush;
        uzheNarisovano_ = true;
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
    Presledovatel vrag_;
    bool uzheNarisovano_ = false;
    bool obnovlyatNaMeste_ = false;
};

int main() {
    Igra igra;
    igra.zapustit();
    return 0;
}
