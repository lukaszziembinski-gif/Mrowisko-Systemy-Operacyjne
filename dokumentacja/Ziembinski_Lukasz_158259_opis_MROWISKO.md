# Temat 2 — Mrowisko

## 1. Dane

| Pole | Wartość |
| --- | --- |
| Nazwisko | **Ziembiński** |
| Imię | **Łukasz** |
| Numer albumu | **158259** |
| Przedmiot | Systemy operacyjne, studia stacjonarne, 2026/2027 |
| Wybrany temat | Temat 2 — Mrowisko |
| Publiczne repozytorium GitHub | **https://github.com/lukaszziembinski-gif/Mrowisko-Systemy-Operacyjne.git** |


## 2. Opis zadania

### 2.1. Populacja i dostęp do spichlerza

Początkowo populacja składa się z `M` aktywnych mrówek robotnic. Każda robotnica
jest reprezentowana przez osobny proces. W głębi gniazda znajduje się centralny
spichlerz o początkowej pojemności `K0` (parametr `K` z wytycznych), przy czym
`1 ≤ K0 < M / 2`. Aktualny limit osobników w spichlerzu oznaczamy jako `Kcurrent`;
na początku `Kcurrent = K0`. Pojemność spichlerza nie jest limitem całej populacji.

Powierzchnię ze spichlerzem łączą trzy wąskie, dwukierunkowe szyby transportowe.
Każdy szyb jest sekcją krytyczną: w danej chwili umożliwia ruch wyłącznie w jednym
kierunku. Domyślnie w każdym szybie może przebywać równocześnie 100 robotnic.
Pojemności trzech szybów można niezależnie zmienić przy uruchomieniu opcją
`--shaft-capacities 100,100,100`, podając trzy dodatnie liczby całkowite.
Różne szyby mogą jednocześnie obsługiwać różne kierunki. Arbitraż dostępu
ma zapobiegać zakleszczeniom i zapewniać możliwość opuszczenia spichlerza przez
robotnice, również przy dużej liczbie oczekujących na wejście.

Liczba osobników w spichlerzu nie może przekraczać aktualnego limitu, z wyjątkiem
przejściowego stanu po jego nagłym zmniejszeniu, gdy wymagana jest ewakuacja
nadmiarowych osobników. Robotnica oczekująca na wejście dłużej niż `Tc` kończy
działanie w sposób kontrolowany i zwalnia posiadane zasoby.

### 2.2. Cykl życia robotnicy

Robotnica powtarza następujący cykl aprowizacyjny:

1. Oczekuje na możliwość wejścia do mrowiska przez dostępny szyb(Sprawdza do ktorego szybu jest najmniejsza kolejka).
2. Przechodzi szybem w kierunku spichlerza z zachowaniem zasad synchronizacji.
3. Rozładowuje zasoby w spichlerzu przez losowy czas `Di`.
4. Opuszcza spichlerz i przechodzi dostępnym szybem na powierzchnię.
5. Rejestruje ukończenie cyklu transportowego.

Życie robotnicy jest ograniczone maksymalną liczbą ukończonych cykli `Ei`.
Po wyczerpaniu tego limitu robotnica nie rozpoczyna kolejnego cyklu, kończy proces
i zwalnia zasoby. Kontrolowane zakończenie jest wymagane również po przekroczeniu
czasu oczekiwania `Tc` oraz przy kończeniu symulacji.

### 2.3. Królowa i reprodukcja

Królowa jest osobnym procesem. Co `Tink` podejmuje próbę utworzenia jak
największej liczby nowych robotnic w ramach dostępnych zasobów. Larwy są
przekształcane bezpośrednio w nowe procesy robotnic. Komora lęgowa ma
`Kcurrent` miejsc, niezależnych od miejsc w spichlerzu. Narodziny wymagają wolnego
miejsca w komorze lęgowej i dostępnego limitu całkowitej populacji robotnic
`Pmax`. Domyślnie `Pmax = 2*M`; limit można zmienić przy uruchomieniu opcją
`--max-workers`, przy czym musi wynosić co najmniej `M` i mieścić się w limicie
procesów dostępnym dla użytkownika. Nie obejmuje królowej ani procesów obsługi.
Nowa robotnica rozpoczyna działanie na powierzchni, poza spichlerzem.

Na początku każdego okresu `Tink` królowa jednokrotnie wyznacza wielkość
pokolenia jako minimum liczby wolnych miejsc w komorze lęgowej oraz pozostałego
limitu populacji. Rezerwuje wymagane miejsca dla całego pokolenia przed
rozpoczęciem tworzenia procesów. Limit `Pmax` uwzględnia żywe robotnice oraz
rezerwacje narodzin, dzięki czemu równoczesne zdarzenia nie powodują jego
przekroczenia. Po wylęgu miejsce w komorze lęgowej jest zwalniane, a rezerwacja
populacji jest zastępowana wpisem żywej robotnicy. Błąd utworzenia procesu
zwalnia obie rezerwacje przypisane do nieutworzonej robotnicy. Brak dostępnych
miejsc powoduje pominięcie narodzin w danym okresie. Miejsca zwolnione po
wyznaczeniu wielkości pokolenia mogą zostać wykorzystane do kolejnych narodzin
dopiero w następnym okresie `Tink`.
Przy zmniejszeniu `Kcurrent` nowe inkubacje są wstrzymane, dopóki zajętość
komory lęgowej nie pozwoli na rezerwację w ramach nowego limitu.

Zmiany pojemności spichlerza i komory lęgowej nie zmieniają `Pmax`. Po śmierci
królowej reprodukcja ustaje, a populacja stopniowo zanika wskutek kończenia
działania istniejących robotnic. Zamknięcie ostatniego wejścia również natychmiast
wstrzymuje reprodukcję i nowe rezerwacje narodzin.

### 2.4. Przyroda i sygnały

Program przyrody reprezentuje zewnętrzne oddziaływania na mrowisko i przesyła
sygnały do procesu głównego symulacji.

| Zdarzenie | Wymagane zachowanie |
| --- | --- |
| `SIGUSR1` — rozbudowa | Ustawienie `Kcurrent = min(2*K0, 2*Kcurrent)`: podwojenie bieżącej pojemności, maksymalnie do dwukrotności pojemności początkowej. Limit całkowitej populacji `Pmax` pozostaje bez zmian. |
| `SIGUSR2` — zniszczenie | Ustawienie `Kcurrent = max(1, int(Kcurrent/2))`, z odrzuceniem części ułamkowej. Wstrzymanie nowych wejść podczas przekroczenia nowego limitu oraz bezzwłoczne rozpoczęcie ewakuacji nadmiarowych osobników ze spichlerza. Limit `Pmax` pozostaje bez zmian. |
| `SIGRTMIN` — zamknięcie wskazanego wejścia | Zamknięcie wejścia o numerze 1–3. Robotnice już będące w szybie kończą przejście; nowe przejścia w obu kierunkach są blokowane. Możliwe jest kolejno zamknięcie wszystkich wejść. |
| Upływ `Tk` od zamknięcia ostatniego wejścia | Wszystkie mrówki znajdujące się w mrowisku wraz z królową kończą działanie w sposób kontrolowany i zwalniają zasoby. |

Numer zamykanego wejścia jest przesyłany przez `sigqueue()` w polu `sival_int`.
Proces główny instaluje obsługę `SIGRTMIN` przez `sigaction()` z flagą `SA_SIGINFO`
i odczytuje numer z `siginfo_t.si_value.sival_int`. W ten sposób własna obsługa
sygnału zastępuje jego domyślne działanie. Numer nie jest argumentem
konfiguracyjnym samego `sigaction()`. Powtórne zamknięcie tego samego wejścia nie
zmienia stanu ani nie uruchamia ponownie odliczania `Tk`.

Po zamknięciu ostatniego wejścia reprodukcja zostaje wstrzymana i rozpoczyna się
odliczanie `Tk`. Robotnice na powierzchni nadal podlegają swojemu czasowi
oczekiwania `Tc`; zamknięcie wejść nie zeruje rozpoczętego oczekiwania. Po upływie
`Tk` kończą działanie królowa i osobniki pozostające wewnątrz mrowiska. Robotnice,
które ukończą rozpoczęte przejście na powierzchnię, również podlegają zasadzie
`Tc` przy kolejnym oczekiwaniu na wejście. Proces główny czeka na zakończenie
wszystkich robotnic i dopiero wtedy usuwa współdzielone zasoby, nawet gdy trwa to
dłużej niż `Tk`.

### 2.5. Parametry

| Parametr | Znaczenie |
| --- | --- |
| `M` | Początkowa liczba aktywnych robotnic. |
| `K0` | Początkowa pojemność centralnego spichlerza, czyli `K` z wytycznych; `1 ≤ K0 < M / 2`. Stały punkt odniesienia dla maksimum `2*K0`. |
| `Kcurrent` | Bieżąca pojemność spichlerza, początkowo `K0`; również liczba niezależnych miejsc w komorze lęgowej. |
| `Pmax` | Limit całkowitej populacji robotnic, domyślnie `2*M`; zmieniany przez `--max-workers`. |
| Pojemności szybów | Domyślnie `100,100,100`; niezależnie konfigurowane przez `--shaft-capacities`. |
| `Tc` | Maksymalny czas oczekiwania robotnicy na wejście. |
| `Di` | Losowy czas rozładunku zasobów przez daną robotnicę. |
| `Ei` | Maksymalna liczba ukończonych cykli danej robotnicy. |
| `Tink` | Odstęp pomiędzy próbami utworzenia największego możliwego pokolenia w ramach wolnych miejsc w komorze lęgowej i limitu populacji. |
| `Tk` | Czas od zamknięcia ostatniego wejścia do zakończenia działania osobników wewnątrz mrowiska i królowej. |

Zakresy losowania, jednostki czasu i pozostałe parametry uruchomienia zostaną
udokumentowane wraz z implementacją. Zmiany bieżącej pojemności muszą być
odróżniane w logach od wartości początkowej `K0` i limitu populacji `Pmax`.

## 3. Sposób realizacji

1. **Podział na procesy.** Zostaną przygotowane osobne programy dla królowej,
   robotnicy i przyrody. Procesy będą uruchamiane za pomocą `fork()` i `exec()`. Każda
   robotnica będzie samodzielnie wykonywać swój cykl, dzięki czemu proces główny
   nie będzie sterował każdym jej krokiem.

2. **Dostęp do szybów i spichlerza.** Zostaną wykorzystane mechanizmy blokujące,
   np. semafory. Robotnica, która nie może przejść dalej, będzie czekać na
   zwolnienie miejsca bez ciągłego sprawdzania warunku w pętli. Wspólne liczniki
   zostaną zabezpieczone, aby równoczesne wejścia, wyjścia, narodziny i zmiany
   pojemności nie prowadziły do błędnego stanu populacji lub zajętości spichlerza.

3. **Sprawdzanie parametrów.** Przed rozpoczęciem symulacji program sprawdzi
   zależność `K0 < M / 2`, czasy, limity cykli, trzy dodatnie pojemności szybów
   oraz `Pmax ≥ M`. Sprawdzi również, czy użytkownik może uruchomić żądaną liczbę
   procesów, uwzględniając królową i procesy obsługi poza limitem `Pmax`.
   W razie błędnych danych wyświetli komunikat wskazujący, co trzeba poprawić.

4. **Obsługa błędów.** Wyniki wywołań systemowych będą sprawdzane, a błędy
   obsługiwane z użyciem `perror()` oraz `errno`. Jeżeli nie uda się utworzyć robotnicy,
   program zwolni zarezerwowane dla niej miejsca.

5. **Uprawnienia i sprzątanie zasobów.** Zasobom systemowym zostaną nadane tylko
   uprawnienia potrzebne do pracy. Przy kończeniu działania procesy zwolnią swoje
   zasoby, a ich rodzice odbiorą informacje o zakończeniu. Po wyjściu ostatniej
   robotnicy program usunie utworzone zasoby IPC.

6. **Zapis przebiegu symulacji.** Przebieg będzie zapisywany w logach tekstowych.
   Każdy wpis będzie zawierał czas, identyfikator procesu i opis zdarzenia.
   Rejestrowane będą też zajętość i limit spichlerza, numer szybu i kierunek przejścia, narodziny,
   ukończone cykle, odebrane sygnały oraz przyczyny zakończenia procesów.
   Pozwoli to prześledzić działanie mrowiska i ustalić, w którym momencie pojawił
   się ewentualny problem.

## 4. Przyjęte założenia projektowe

Poniższe ustalenia precyzują interpretację opisu tematu i wybrane wartości
domyślne projektu.

1. **Pojemność spichlerza a liczebność populacji.** `K0` oznacza początkowy,
   a `Kcurrent` bieżący limit osobników w spichlerzu. Całkowita populacja ma
   osobny limit `Pmax`, domyślnie `2*M`, zmieniany przez `--max-workers`.
   Komora lęgowa ma `Kcurrent` niezależnych miejsc. Co `Tink` królowa wyznacza
   największe możliwe pokolenie na podstawie wolnych miejsc w komorze lęgowej
   i pozostałego limitu populacji, a następnie rezerwuje miejsca dla całej grupy.
   Wielkość pokolenia jest wyznaczana raz na okres; zwolnione później miejsca
   służą kolejnemu pokoleniu. Nowe robotnice rozpoczynają działanie na powierzchni.
2. **Zmiany pojemności.** `K0` pozostaje niezmienne. Rozbudowa podwaja
   `Kcurrent`, najwyżej do `2*K0`. Zniszczenie stosuje `max(1, int(Kcurrent/2))`;
   dla dodatniej pojemności oznacza to odrzucenie części ułamkowej. Oba zdarzenia
   zmieniają również pojemność komory lęgowej, ale nie zmieniają `Pmax`.
3. **Przepustowość szybów.** Domyślna pojemność każdego szybu wynosi 100.
   Opcja `--shaft-capacities 100,100,100` pozwala określić niezależne pojemności
   przy uruchomieniu przez podanie trzech dodatnich liczb całkowitych. Wartość
   100 jest domyślna, nie stanowi górnego limitu konfiguracji. Każdy szyb
   w danej chwili obsługuje tylko jeden kierunek;
   arbitraż musi zapobiegać zakleszczeniom i umożliwiać opróżnianie spichlerza.
4. **Trzeci sygnał i numer wejścia.** Zamykanie wejścia obsługuje `SIGRTMIN`,
   przesyłany przez `sigqueue()` z numerem 1–3 w `sival_int`. Obsługa zarejestrowana
   przez `sigaction()` z `SA_SIGINFO` odczytuje ten numer z informacji o sygnale.
5. **Zamknięcie zajętego szybu i zakończenie.** Nowe przejścia są blokowane,
   a już rozpoczęte są kontynuowane. Zamknięcie ostatniego wejścia zatrzymuje
   reprodukcję i rozpoczyna odliczanie `Tk`. Po tym czasie królowa i osobniki
   pozostające wewnątrz kończą działanie. Robotnice na powierzchni kończą
   oczekiwanie według własnego `Tc`, bez zerowania czasu po zamknięciu wejść.
   Proces główny czeka na wszystkie procesy robotnic przed usunięciem zasobów.

