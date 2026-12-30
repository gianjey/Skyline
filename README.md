# Skyline

**English** | [Italiano](README.it.md)

Project for the Algorithms and Data Structures Laboratory course (teachers M. Goldwurm and S. Aguzzoli, exam session of 5 September 2003).

The program builds a city made of rectangular buildings, computes its **skyline** (the outline the buildings draw against the sky) and shows it as a list of points or as a drawing.

It is written in C, in the style of the Turbo C programs of that time: a text menu on the console and drawing on a 640x480 VGA screen with 16 colours. It runs on **Windows 10 and Windows 11** with no external libraries. The menu and the messages of the program are in Italian.

![The skyline of a random city, drawn by the program](docs/skyline.png)

*The skyline of a city generated with "Citta Random": diameter 620, 45 buildings at most 400 high and at most 60 wide. The outline is 4646 units long.*

## What it does

The city is a strip of ground `n` units long (the *diameter*, at most 25000). Each building is described by three integers:

| Value | Meaning | Allowed values |
|---|---|---|
| position | abscissa of the left side | 0 or more |
| base | width | at least 1, with position + base ≤ diameter |
| height | height | 1 to 30000 |

> This is a simplified version of the [original assignment](#original-project-assignment), which describes a city in three dimensions with blocks, volumes and streets. Here the buildings all stand on one line and the program computes a single outline.

The menu offers these operations:

| Option | What it does |
|---|---|
| 1. Costruisci Citta | Creates an empty city of the given diameter, discarding the previous one |
| 2. Visualizza Citta | Shows the buildings as a list (**e**, "elenco") or as a drawing (**g**, "grafica") |
| 3. Inserisci Edificio | Adds a building: `position,base,height` (for example `10,20,50`) |
| 4. Elimina Edificio | Removes the building with those three values |
| 5. Citta Random | Creates a city with random buildings, given their number, maximum height and maximum base |
| 6. Calcola skyline | Computes the skyline of the current city |
| 7. Visualizza Skyline | Shows the skyline as points (**p**) or as a drawing (**g**), optionally with the city underneath |
| 8. Lunghezza Skyline | Prints the total length of the outline |
| 9. Esperimento | Repeats "random city + skyline" several times and reports times and average length |
| 0. Per finire | Exits |

The skyline does not update by itself: after the city has changed it must be computed again with option 6. If it is out of date, options 7 and 8 say so.

In the single-key choices (`e`/`g`, `p`/`g`, `s`/`n` for yes/no) there is no need to press Enter; `Esc` cancels.

### Example

With a city of diameter 100 and the buildings `10,20,50` and `60,5,80`, the skyline as points is:

```
0,0   10,0   10,50   30,50   30,0   60,0   60,80   65,80   65,0   100,0
```

and its length is 360 units.

The same example on the console, from a real run of the program (the output is cut where the `...` are):

<img src="docs/console_menu.png" alt="Console session: the menu, the list of the two buildings, the skyline as points and its length" width="620">

## Build and run

You need Windows 10 or 11, [CMake](https://cmake.org/) 3.16 or later and a C compiler. The project was compiled and tested with Visual Studio 2022; the code uses only standard C (C99 in `CMakeLists.txt`) and Win32 APIs. On 29 December 2026 it was also compiled, in Debug, with Visual Studio 2026 (MSVC 14.52) and with MinGW-w64 (gcc 15.2, `cmake -G "MinGW Makefiles"`): no compiler warnings and five tests passed out of five with both. With MinGW the executable is `build\skyline.exe`, and the memory checks of the tests that rely on the Debug library of Visual C++ are not active.

```
cmake -S . -B build
cmake --build build --config Release
build\Release\skyline.exe
```

With Visual Studio you can also open the project folder directly (*File > Open > Folder*): it recognises `CMakeLists.txt` by itself.

## How the code is organized

| File | Content |
|---|---|
| `src/skyline.c`, `skyline.h` | The logic: sorted list of buildings, computation of the skyline and of its length. No input/output |
| `src/tcgraph.c`, `tcgraph.h` | The Turbo C style graphics, built on the Windows APIs |
| `src/vista.c`, `vista.h` | The drawing of ground, buildings and skyline |
| `src/main.c` | The menu and the reading of data from the keyboard |
| `tests/` | The automated tests |
| `CMakeLists.txt` | Build: three static libraries (`skyline_logica`, `tcgraph`, `skyline_vista`), the `skyline` program, two test programs and the five tests |
| `docs/` | The five images of this page |
| `LICENSE` | GNU General Public License, version 3 |

### How the skyline is computed

1. The buildings are kept in a linked list, sorted by position.
2. `InserisciCoordinate` fills an array `a[0..n]`: for each abscissa, the height of the tallest building that covers it.
3. `CalcolaSkyline` goes through the array only once and adds two nodes to the skyline every time the height goes up or down. The skyline is a list of points `(x, y)` that starts at `(0, 0)` and ends at `(n, 0)`.
4. `LunghezzaSkyline` adds up the horizontal and vertical stretches between each point and the next.

Since the heights are sampled on the integer abscissas, two buildings that end and begin on consecutive abscissas (for example one up to 5 and one from 6) come out joined.

## The Turbo C style graphics

The previous version used the WinBGIm library, a copy of the Borland graphics for Windows: about forty files foreign to the project, between library sources and files of an old version of Visual Studio. It has been removed. In its place there is `tcgraph`, a single source file that talks directly to Windows (Win32 and GDI) and needs no driver or DLL next to the executable.

The code that draws is still that of a Turbo C program:

```c
int gdriver = DETECT, gmode;

initgraph(&gdriver, &gmode, "");
if (graphresult() != grOk) { /* error */ }

setcolor(YELLOW);
line(0, 479, 100, 479);
outtextxy(4, 2, "Skyline");

getch();
closegraph();
```

### Available functions

| Group | Functions |
|---|---|
| Opening and closing | `initgraph`, `closegraph`, `graphresult`, `grapherrormsg` |
| Colours | `setcolor`, `getcolor`, `setbkcolor`, `getbkcolor`, `setfillstyle` and the 16 constants from `BLACK` to `WHITE` |
| Drawing | `line`, `rectangle`, `bar`, `putpixel`, `getpixel`, `cleardevice`, `getmaxx`, `getmaxy` |
| Text | `outtextxy`, `textwidth`, `textheight` |
| Keyboard and console | `getch`, `kbhit`, `clrscr`, `delay` |
| Additions | `setwindowtitle`, `tc_savebmp` (saves the screen to a BMP file) |

### How it works

- **The screen is a bitmap in memory.** `initgraph` creates an image of 640x480 pixels (640x350 and 640x200 in the other VGA modes). All the drawing functions write there, with the 16-colour VGA palette and the origin at the top left.
- **The window has its own thread.** So it stays alive, and can be moved and resized, even while the program is stopped on the console waiting for the user.
- **The enlargement is by an integer factor.** When Windows asks to redraw the window, the bitmap is copied enlarged 2, 3, 4 times, with no smoothing: each Turbo C pixel becomes a sharp square. The window opens at the largest size that fits on the screen and takes into account the high-density monitors of Windows 10 and 11, which would otherwise show it blurred.
- **`getch` listens to both the window and the console.** It does not matter which of the two has the focus when the key is pressed. Closing the window with the mouse is the same as pressing `Esc`.
- **`closegraph` releases everything.** It closes the window, waits for its thread to end and frees bitmap, font and handles. The graphics can be opened and closed as many times as needed.
- **The text** uses the Windows fixed-pitch `Terminal` font, with no smoothing, similar to that of text mode.

Differences from Turbo C: the `initgraph` parameter with the path of the drivers is accepted but ignored; `setbkcolor` takes effect from the next `cleardevice`; `setfillstyle` knows only the solid fill and the empty one.

### How the city is drawn

As in the original program, the ground is the last row of the screen and the vertical axis is upside down: a height `y` ends up in row `479 - y`. The ground is dark grey, the buildings light grey, the skyline yellow.

The same city as in the picture at the top of the page, with the buildings under the skyline (option 7, answers `g` and `s`):

![The buildings in grey and the skyline in yellow](docs/citta_e_skyline.png)

If the city fits on the screen the scale is 1:1. If it is wider than 639 units or taller than the available space, `PreparaVista` shrinks it as much as needed, separately in the horizontal and in the vertical direction; the scale used is written at the top. Before, large cities simply went off the screen. Below, a city of diameter 25000 with about 400 buildings up to 30000 high:

![A city of diameter 25000 shrunk to fit on the screen](docs/schermata.png)

## Memory management: errors fixed

| Error in the previous version | Fix |
|---|---|
| A building rejected because it was too large left its node allocated for ever | The data is checked before allocating |
| A negative position, base or height made the program write outside the array of ordinates | Values rejected; the indexes are brought back inside the array anyway |
| A city larger than 25000, or of negative size, made the program write outside the array | Size accepted only between 1 and 25000 |
| Asking for the length or the drawing of the skyline before computing it used a null pointer | The program warns and goes back to the menu |
| After the first display the graphics window was closed and never reopened: the following drawings used a destroyed window | The graphics are opened and closed at every display |
| A maximum height or maximum base equal to 0 in "Citta Random" gave a division by zero; the same with 0 iterations in the experiment | Values rejected |
| The result of `malloc` was never checked | If memory runs out the operation fails with a message and nothing is left half allocated |
| A non-numeric input at the menu sent the program into an endless loop | The input is read line by line and asked again if it is not valid |
| Removing a building that was not at the head of the list did not compare the base | Position, base and height are compared |
| Each node of the skyline was added by going through the whole list again | A pointer to the tail is kept |
| With very tall buildings the length could exceed the capacity of a `long` | Height limited to 30000 |

## Tests

```
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

| Test | What it checks |
|---|---|
| `logica` | Insertion, removal, skyline and length on known cases and on random cities up to 25000. In Debug it makes each allocation fail in turn and verifies that no memory is left allocated |
| `grafica` | Really opens the window, draws and reads the pixels back; simulates keys and the closing of the window; opens and closes the graphics 60 times, verifying that GDI objects, windows and handles do not grow |
| `programma` | Runs the real program with the commands of `tests/programma_input.txt` in place of the keyboard, going through all the options of the menu |
| `programma_input_interrotto` | Verifies that the program exits cleanly if the input ends in the middle of an operation |
| `programma_interrotto_ovunque` | Repeats the `programma` test stopping the input after each line: the program must exit with no errors and no memory allocated at each of the 81 points, even with the graphics window open or in the middle of an experiment |

During the tests the graphics window appears on the screen several times, for a few seconds.

The run of 30 December 2026 on the MinGW build (gcc 15.2), five tests passed out of five:

<img src="docs/ctest.png" alt="Output of ctest: 5 tests passed out of 5" width="560">

### When memory is freed

- **Exit with option 0**: `main` deallocates the skyline and the list of buildings.
- **End of input** (for example when the commands come from a file): `Termina` closes the graphics if they are open, deallocates the two lists and exits.
- **Closing of the graphics window**, with a key or with the mouse: `closegraph` releases bitmap, font, thread and handles; the city stays in memory because the program goes back to the menu.
- **New city, new skyline, new iteration of the experiment**: the previous lists are deallocated before new ones are created.
- **Closing of the console or Ctrl+C**: Windows ends the process and takes back all its memory; in this case the deallocation code of the program is not run.

Debug builds with Visual Studio list at the end every block of memory that was not freed, and the tests of the program rely on this list: so it is best to run them in Debug. To look also for writes outside the blocks and use of memory already freed, compile with AddressSanitizer:

```
cmake -S . -B build-asan -DSKYLINE_ASAN=ON
cmake --build build-asan --config Debug
ctest --test-dir build-asan -C Debug --output-on-failure
```

(from a Visual Studio "Developer Command Prompt", which puts the AddressSanitizer DLL in the `PATH`).

## Original project assignment

The text below is the original assignment, in Italian as it was handed out; it is not translated.

<details>
<summary>Testo della consegna (appello del 5 settembre 2003, consegna entro il 23 settembre 2003)</summary>

**Il problema**  
La skyline di una città e il profilo che i suoi palazzi ed edifici delineano quando essa è osservata da una
qualche angolazione.  
Obiettivo del progetto è studiare i profili originati dalla disposizione di edifici di forma semplificata
(parallelepipedi) nell’area piana di una città.  
Formalmente la città è rappresentata dal piano P di equazione z = 0 in uno spazio euclideo tridimensionale:  
P = {(x, y, 0) | x, y ∈ R}.  
Un edificio è un parallelepipedo la cui base poggia sul piano P della città, ed è completamente specificato
dai parametri:  
• Coordinate del vertice inferiore sinistro della base: (x0, y0) ∈ Z2:  
• x-estensione della base: 0 < lx ∈ Z.  
• y-estensione della base: 0 < ly ∈ Z.  
• Altezza: 0 < h ∈ Z.

Dunque, denoteremo con E(x0, y0, lx, ly, h) l’edificio descritto dal seguente sottoinsieme di R3:
E(x0, y0, lx, ly, h) = {(x, y, z) | x0 ≤ x ≤ x0 + lx, y0 ≤ y ≤ y0 + ly, 0 ≤ z ≤ h}.  
La x-proiezione dell’edificio E(x0, y0, lx, ly, h) è l’insieme {(x, 0, z) | (x, y0, z) ∈ E(x0, y0, lx, ly, h)}.  
La y-proiezione dell’edificio E(x0, y0, lx, ly, h) è l’insieme {(0, y, z) | (x0, y, z) ∈ E(x0, y0, lx, ly, h)}.

L’x-profilo di una città è dato dalla unione delle x-proiezioni degli edifici presenti in citt`a unita alla retta
delle ascisse {(x, 0, 0) | x ∈ R}. L’y-profilo di una città è dato dalla unione delle y-proiezioni degli edifici
presenti in città unita alla retta delle ordinate {(0, y, 0) | y ∈ R}.

La città nasce inizialmente vuota. La costruzione di un nuovo edificio avverrà specificandone i parametri
nell’operazione di introduzione.

E possibile sovrapporre edifici, tali sovrapposizioni contribuiscono a definire un isolato (nota che la
sovrapposizione di due o più edifici va pensata come la “fusione” degli edifici in questione, vale a dire le
parti in sovrapposizione costituiscono l’intersezione insiemistica degli edifici suddetti).

Un isolato è un’unione di edifici connessa e massimale:  
Un’unione U di edifici è connessa se ogni due punti appartenenti ad U sono congiungibili da una spezzata completamente giacente in U (ricordiamo che
una spezzata è una curva continua costituita da una successione finita di segmenti).  
Un’unione connessa 1 di edifici è massimale se non è possibile aggiungervi alcun edificio già presente in cittè senza perdere la
connessione.

Il volume di un isolato è il volume geometrico dell’isolato inteso come sottoinsieme di R3.

Dunque un punto (x, y, z) può appartenere a nessuno o a uno o a più edifici, ed appartiene ad almeno un
edificio se e solo se appartiene ad un unico isolato.

Nella città possono essere costruite delle strade che a volte richiedono la demolizione di parti di edifici.

Una y-strada è specificata dalla sua ampiezza (a, b) ∈ Z2.

Formalmente: yS(a, b) = {(x, y, 0) | a < y < b, x ∈ R}.  
Una x-strada è specificata dalla sua ampiezza (c, d) ∈ Z2.

Formalmente: xS(c, d) = {(x, y, 0) | c < x < d, y ∈ R}.  
La costruzione della y-strada yS(a, b) prevede la demolizione di tutte le parti di edifici che occupano
lo spazio per cui deve passare la strada: tali demolizioni comportano la modifica degli edifici stessi in
accordo con la procedura seguente.

Sia E(x0, y0, lx, ly, h) un generico edificio presente al momento della costruzione della strada yS(a, b).  
Si consideri l’insieme E0: E0 = E(x0, y0, lx, ly, h) \ {(x, y, z) | (x, y, 0) ∈ yS(a, b), z ∈ R}.  
Si noti che E0 può in genere non essere esprimibile come un unico parallelepipedo, ma sempre come l’unione
di un numero finito di parallelepipedi e di un numero finito di rettangoli: tali rettangoli rappresentano
facciate “residue” di edifici per il resto demoliti (ad esempio la y-strada ys(8, 15) demolisce tutto l’edificio
E(25, 8, 10, 3, 7) tranne la sua facciata {(x, 8, z) | 25 ≤ x ≤ 35, 0 ≤ z ≤ 7}).

Possiamo dunque ritenere E0 un’unione finita (e in genere non connessa) di edifici e di facciate “residue”.

Per terminare l’opera di demolizione, consideriamo ora l’insieme E00 ottenuto sottraendo a E0 ogni facciata “residua”.  
Al termine della costruzione della strada, ogni edificio E(x0, y0, lx, ly, h) sarà stato rimpiazzato da un numero finito
di edifici, precisamente quelli la cui unione costituisce l’insieme E00.  
Analoghe considerazioni si applicano alla costruzione di x-strade xS(c, d). Oxy2

Nell’esempio raffigurato sono presenti i seguenti edifici: E(3, 7, 3, 4, 4), E(5, 6, 6, 3, 5), E(6, 11, 1, 1, 7),
E(10, 0, 3, 2, 2), E(13, 3, 1, 5, 3), E(13, 4, 1, 2, 4).  
Essi danno origine a 3 isolati, di seguito listati: 1) E(3, 7, 3, 4, 4) ∪ E(5, 6, 6, 3, 5) ∪ E(6, 11, 1, 1, 7), 2)
E(10, 0, 3, 2, 2), 3) E(13, 3, 1, 5, 3) ∪ E(13, 4, 1, 2, 4).  
Il volume dell’isolato 1) è (3 × 4 × 4) + (6 × 3 × 5) − (1 × 2 × 4) + (1 × 1 × 7) = 137.  
I profili sono riportati in figura, dove l’x-profilo per comodità è mostrato sullo sfondo della città.  
Usando la specifica data nel seguito sul formato di output dei profili, i profili sono identificati dalle seguenti liste
di vertici:  
x − profilo y − profilo
3 0 0 0
3 4 0 2
5 4 2 2
5 5 2 0
6 5 3 0
6 7 3 3
7 7 4 3
7 5 4 4
11 5 6 4
11 2 6 5
13 2 9 5
13 4 9 4
14 4 11 4
14 0 11 7
12 7
12 0

Si noti che per definizione ai profili appartengono sempre le rette corrispondenti agli assi cartesiani
x, y, dunque il segmento di estremi (0, 2, 0),(0, 3, 0) appartiene all’y-profilo della città.

La costruzione della y-strada yS(5, 7) determina la parziale demolizione dei tre edifici E(5, 6, 6, 3, 5), E(13, 3, 1, 5, 3) e
E(13, 4, 1, 2, 4). In particolare l’edificio E(5, 6, 6, 3, 5) viene rimpiazzato dall’unico edificio E(5, 7, 6, 2, 5),
mentre l’edificio E(13, 3, 1, 5, 3) viene rimpiazzato dai due edifici E(13, 3, 1, 2, 3) e
E(13, 7, 1, 1, 3) e l’edificio E(13, 4, 1, 2, 4) dall’edificio E(13, 4, 1, 1, 4).

L’y-profilo viene alterato dalla costruzione di yS(5, 7) eliminando da esso tutti i punti della forma (0, y, z) per 5 < y < 7,
mentre in questo caso l’x-profilo rimane inalterato.

La costruzione della y-strada yS(4, 7) determina invece la completa demolizione dell’edificio
E(13, 4, 1, 2, 4) (che viene rimpiazzato da ∅) e l’alterazione anche dell’x-profilo che in tal modo perde tutti
i punti (x, 0, z) con 13 < x < 14, 3 < z ≤ 4.

Si richiede di implementare una struttura dati efficiente che permetta di eseguire le operazioni seguenti
(si tenga presente che la minima porzione rettangolare di piano contenente tutte le basi di edifici è in
genere molto grande rispetto al numero di edifici, quindi non è sicuramente efficiente rappresentare il
piano mediante una matrice).

- crea()  
Crea una città inizialmente vuota, distruggendo tutti gli edifici attualmente presenti.  
- inserisci(x0, y0, lx, ly, h)  
Inserisce nella città l’edificio E(x0, y0, lx, ly, h).  
- elimina(x, y)  
Elimina dalla città ogni edificio la cui base contiene il punto (x, y, 0).  
- isolati()  
Restituisce il numero di isolati presenti in città.  
- volume(x, y)  
Restituisce il volume dell’isolato contenente il punto (x, y, 0). Restituisce 0 se (x, y, 0) non appartiene ad alcun edificio.  
- x-profilo()  
Restituisce l’x-profilo della città secondo il formato specificato nell’apposita sezione.  
- y-profilo()  
Restituisce l’y-profilo della città secondo il formato specificato nell’apposita sezione.  
- y-strada(y0, y1)  
Costruisce la y-strada yS(y0, y1).  
- x-strada(x0, x1)  
Costruisce la x-strada xS(x0, x1).

**Specifiche di implementazione**

Il programma deve leggere dallo standard input (stdin) una sequenza di linee (separate da \n), ciascuna
delle quali corrisponde a una linea della prima colonna della Tabella 1, dove x, y, l, m, h sono numeri naturali
e i vari elementi sulla linea sono separati da uno o più spazi. Quando una linea è letta viene eseguita
l’operazione ad essa associata e viene stampato l’eventuale output prodotto dall’esecuzione dell’operazione
associata; tutte le operazioni di stampa sono effettuate sullo standard output (stdout) e ogni operazione
deve iniziare su una nuova linea.

Formato per l’output di profili di città  
Siano xmin e xmax rispettivamente le ascisse minima e massima dei punti appartenenti alle x-proiezioni
degli edifici della città. Sia H il sottoinsieme dell’x-profilo della città costituito dai punti (x, 0, z)
per i quali vale xmin ≤ x ≤ xmax. H è l’unione di un numero finito di rettangoli e del segmento
{(x, 0, 0) | xmin ≤ x ≤ xmax}: H è connesso e il suo contorno è dunque una successione finita di segmenti,
alternatamente orizzontali (aventi z costante) e verticali (aventi x costante).

L’intersezione di ogni coppia di segmenti consecutivi origina un vertice (x, 0, z) ∈ Z3.

Sia (x1, 0, z1) il primo di tali vertici secondo l’ordine lessicografico: (x, 0, z) < (x0, 0, z0) se e solo se
(x < x0) o (x = x0e z < z0).  
Necessariamente z1 = 0 e x1 = xmin. Il vertice (x1, 0, z1) sarà il primo vertice della nostra presentazione di H.  
Dato l’i-esimo vertice (xi, 0, zi), l’(i + 1)-esimo vertice sarà il vertice immediantamente successivo a (xi, 0, zi)
nella visita dei vertici di H in ordine orario. L’ultimo vertice (xu, 0, zu) di H è (xmax, 0, 0).

Avendo costruito la successione (x1, 0, z1),(x2, 0, z2), . . . ,(xi, 0, zi), . . . ,(xu, 0, zu) dei vertici di H,
la si 4 Linea di input Operazione c crea () i x y l m h inserisci (x, y, l, m, h) e x y elimina (x, y)
I isolati ()  
v x y volume (x, y)  
x x-profilo ()  
y y-profilo ()  
Y x y y-strada (x, y)  
X x y x-strada (x, y)  
f Termina l’esecuzione del programma  
Tabella 1: Specifiche del programma  
emetta in output secondo il formato seguente:  
x1 z1  
x2 z2  
.  
.  
.  
.  
.  
.  
xi zi  
.  
.  
.  
.  
.  
.  
xu zu

Analoghe specifiche si applicano all’output di y-profili considerando vertici della forma (0, y, z) al posto
di (x, 0, z) ed adattando le precedenti definizioni in modo naturale.

**Nota:** Non devono essere presenti vincoli sulla dimensione del piano, degli edifici e delle strade e sul
numero di edifici (se non quelli determinati dal tipo di dato intero).

Non si richiede – anzi si sconsiglia – l’uso di grafica, se non per test personali: in modo particolare, non si usi conio.h e neppure clrscr().  
Nota: Per semplicità si suppone che l’input sia sempre conforme alle specifiche di Tabella 1, per cui non è necessario controllare la correttezza dell’input.

**Esempio**  
Si supponga che le linee di input siano:  
c  
i 4 6 5 6 2  
i 2 8 14 2 4  
i 13 4 2 7 7  
I  
i 11 13 2 2 7  
5  
I  
v 2 10  
x  
y  
X 6 8  
I  
v 5 10  
e 5 10  
I  
Y 13 15  
I  
x  
f

L’output prodotto dal programma deve essere:  
1  
2  
234  
2 0  
2 4  
11 4  
11 7  
15 7  
15 4  
16 4  
16 0  
4 0  
4 7  
11 7  
11 2  
12 2  
12 0  
13 0  
13 7  
15 7  
15 0  
3  
48  
2  
1  
8 0  
8 4  
13 4  
13 7  
15 7  
15 4  
16 4  
16 0

</details>
