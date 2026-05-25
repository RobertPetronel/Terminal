# Terminal GUI

## Descriere
Acest terminal simuleaza un envirement si permite utilizatorului sa foloseasca comenzile builtin sau comenzile care se afla in variabila PATH.

Problema cunoscuta: comenzile externe pot sa opreasca fortat terminalul prin intermediul unui crash datorita user inputului care nu este implementat.

Comenzi disponibile:
- mkdir <nume>      - creeaza un director
- ls [director]     - listeaza un director
- cd <director>     - schimba directorul curent
- pwd               - afiseaza directorul curent
- whoami            - afiseaza utilizatorul curent
- adduser <nume>    - creeaza un utilizator nou
- su <utilizator>   - seteaza utilizatorul curent
- chown <utilizator> <cale> - schimba proprietarul
- chmod <a+w|a-w> <cale> - seteaza permisiuni (world write)
- touch <fisier>    - creeaza un fisier nou
- rm <cale>         - sterge un fisier sau director
- mv <sursa> <dest> - muta sau redenumeste un fisier
- help              - afiseaza aceasta lista
- exit              - inchide aplicatia

## Instalare
GUI-ul a fost facut folosind SDL2, deci este obligatoriu sa detii acest pachet.
Compilare:
```bash
git clone https://github.com/RobertPetronel/Terminal.git
cd Terminal
./compile.sh
```

## Descriere pentru fiecare fisier:

- utilizator.h/utilizator.cpp: implementarea unitatii care asista la descrierea utilizatorilor
- grupa.h/grupa.cpp: implementarea unitatii care asista la descrierea grupelor
- logger.h/logger.cpp: implementarea sistemului de logare (mai trebuie lucrat)
- permissions.h/permissions.cpp: determina daca utilizatorul poate modifica fisierul
- date_fisier.h/date_fisier.cpp: unitatea de baza care descrie metadata-ul fisierelor sau al directoarelor
- file.h/file.cpp:  implementarea unitatii care asista la descrierea fisierelor
- director.h/director.cpp:  implementarea unitatii care asista la descrierea directoarelor
- exec.h: descrie orice executabil, de exemplu comenzile
- comenzi.h/comenzi.cpp: comenzile builtin
- command_factory.h/command_factory.cpp: crearea comenzilor care for fi retinute prin intermediul la unique pointers
- calculator.h/calculator.cpp: wrapper pentru tot ce a fost mentionat deasupra
- terminal.h/terminal.cpp: interfata grafica propriuzisa
- proiect.cpp: entry point-ul
- CMakeLists.txt: fisierul de CMAKE care contine toate datele de compilare
- compile.sh: script in bash care compileaza programul
- AVL.cpp: fisier care nu l-am scos inca din primul proiect ca am uitat de el
- README.md: acest fisier

## Explicatii la nivel de cod sursa

- Logica in spatele interfatei grafice:

Constantele care determina spacing-ul si alte caracteristici:

```cpp
class Terminal
{
    //...
    // constante pentru GUI:
    static const uint8_t font_data[95][5];
    static constexpr int FONT_WIDTH = 5;
    static constexpr int FONT_HEIGHT = 7;
    static constexpr int FONT_SCALE = 2;
    static constexpr int LINE_SPACING = 6;
};
```

Matricea `font_data` contine un bitmap pentru font, daca acesta este alterat sub orice forma, atunci fontul va aparea distorsionat. O intrebare excelenta ar fi "Cum se obtine datele pentru bitmap?". Raspunsul la aceasta intrebare este de a lua fiecare pixel din caracter, sa colorezi cu un bit de 1 pixeli umpluti, si cu 0 pixeli neumpluti, si dupa sa convertesti rezultatul obtinut in memorie. Astfel, o linie din `font_data` este reprezentarea unui caracter, umplut pe 7 linii si 5 coloane. Aceasta reprezentare da aspectul patratos a numerelor.

Prin metoda Terminal::render() se actualizeaza grafica terminalului, avand grija sa fie apelat de fiecare data cand este redimensionat, tastat un nou caracter sau sters un caracter sau cand este rulata o comanda.

```Terminal::run()``` decide cand va fi apelat render() si va interpreta toate posibilitatile

In plus, a fost adaugat istoric care utilizeaza un vector si cauta toate potrivirile.

Clasa `Calculator` este folosita pentru a rula comenzile propriuzise, pentru a gestiona permisiunile si pentru a interactiona cu sistemul de operare. Pentru a ajuta la aceste scopuri, sunt folosite clasele `Grupa`, `Utilizator`, `DateFisier`, `Executabil`, `CommandFactory`, `Box`, `File`, `Director`, `Logger`, si functiile din fisierul "permissions.h". Astfel responsabilitatile sunt impartite, facand mai usor ca fiecare unitate sa fie testata.

## Design patterns utilizate:

- Singleton: Clasa `Logger` este o clasa de tip singleton, aceasta fiind creata o data si are ca scop sa afiseze mesaje legate de operatiuni pe sistem (crearea utilizatorilor), aceasta putand sa tina informatii de log cu modificari minimale in fisiere de tip ".log".

- Factory: Clasa `CommandFactory` este folosita cu un singur scop, crearea unor unique pointeri catre comenzi, astfel se pot introduce subseturi de comenzi la crearea listelor de comenzi. Acest design pattern este important pentru a simplifica codul si pentru a face debugging mai usor.

- Command Pattern: Comenzile rulate in terminal respecta regula de command pattern. Fiecare comanda este o mostenire a clasei abstracte `Executabil`, fiecare rescriind functia de executie. Prin intermediul acesta, comenzile sunt separate de restul programului si sunt tratate ca bonusuri ale proiectului. Aceasta decizie este importanta pentru a separa logica comenzilor in unitati simplistice, nefiind nevoie sa se modifice direct unitatea centrala `Calculator`, prin urmare aceasta decizie este logica, simplifica codul si usureaza debugging-ul.

Design patternurile de "Factory" si de "Command Pattern" au fost folosite aproximativ simultan pentru a creea functionalitatea principala de a rula comenzile, altfel programul ar fi doar o fereastra care permite sa introduci text, fara alte motive al existentei sale. Design pattern-ul de Singleton are doar scop sa afiseze toate mesajele referitoare la modificarile interne.

## Clase template:

- `Box`: clasa unitate care tine elemente
- `History`: clasa de tip interfata pentru un vector de elemente, utila pentru a obtine istoricul comenzilor rulate

## Documentatie pentru librariile utilizate:
- [filesystem](https://en.cppreference.com/cpp/filesystem)
- [sstream](https://cplusplus.com/reference/sstream/)
- [SDL2](https://github.com/adamajammary/libsdl2gui)
- [chrono](https://en.cppreference.com/cpp/chrono)