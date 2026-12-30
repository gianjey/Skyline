# Skyline

[English](README.md) | **Italiano**

Progetto del Laboratorio di Algoritmi e Strutture Dati (docenti M. Goldwurm e S. Aguzzoli, appello del 5 settembre 2003).

Il programma costruisce una città fatta di edifici rettangolari, ne calcola la **skyline** (il profilo che gli edifici disegnano contro il cielo) e la mostra come elenco di punti oppure in grafica.

È scritto in C, nello stile dei programmi Turbo C dell'epoca: menu testuale sulla console e disegno su uno schermo VGA 640x480 a 16 colori. Gira su **Windows 10 e Windows 11** senza librerie esterne. Il menu e i messaggi del programma sono in italiano.

![La skyline di una città casuale, disegnata dal programma](docs/skyline.png)

*La skyline di una città generata con "Citta Random": diametro 620, 45 edifici alti al massimo 400 e larghi al massimo 60. Il profilo è lungo 4646 unità.*

## Cosa fa

La città è un segmento di terreno lungo `n` unità (il *diametro*, al massimo 25000). Ogni edificio è descritto da tre numeri interi:

| Dato | Significato | Valori ammessi |
|---|---|---|
| posizione | ascissa del lato sinistro | da 0 in su |
| base | larghezza | almeno 1, con posizione + base ≤ diametro |
| altezza | altezza | da 1 a 30000 |

> Questa è una versione semplificata della [traccia originale](#traccia-originale-del-progetto), che descrive una città in tre dimensioni con isolati, volumi e strade. Qui gli edifici stanno tutti su una linea e il programma calcola un solo profilo.

Il menu offre queste operazioni:

| Opzione | Cosa fa |
|---|---|
| 1. Costruisci Citta | Crea una città vuota del diametro indicato, eliminando quella precedente |
| 2. Visualizza Citta | Mostra gli edifici come **e**lenco o in **g**rafica |
| 3. Inserisci Edificio | Aggiunge un edificio: `posizione,base,altezza` (per esempio `10,20,50`) |
| 4. Elimina Edificio | Elimina l'edificio con quei tre valori |
| 5. Citta Random | Crea una città con edifici casuali, dati numero, altezza massima e base massima |
| 6. Calcola skyline | Calcola la skyline della città attuale |
| 7. Visualizza Skyline | Mostra la skyline per **p**unti o in **g**rafica, volendo con la città sotto |
| 8. Lunghezza Skyline | Stampa la lunghezza totale del profilo |
| 9. Esperimento | Ripete più volte "città casuale + skyline" e riporta tempi e lunghezza media |
| 0. Per finire | Esce |

La skyline non si aggiorna da sola: dopo aver cambiato la città va ricalcolata con l'opzione 6. Se è rimasta indietro, le opzioni 7 e 8 lo segnalano.

Nelle scelte a tasto singolo (`e`/`g`, `p`/`g`, `s`/`n`) non serve premere Invio; `Esc` annulla.

### Esempio

Con una città di diametro 100 e gli edifici `10,20,50` e `60,5,80`, la skyline per punti è:

```
0,0   10,0   10,50   30,50   30,0   60,0   60,80   65,80   65,0   100,0
```

e la sua lunghezza è 360 unità.

Lo stesso esempio sulla console, da un'esecuzione reale del programma (l'output è tagliato dove ci sono i `...`):

<img src="docs/console_menu.png" alt="Sessione sulla console: il menu, l'elenco dei due edifici, la skyline per punti e la sua lunghezza" width="620">

## Compilare ed eseguire

Servono Windows 10 o 11, [CMake](https://cmake.org/) 3.16 o successivo e un compilatore C. Il progetto è stato compilato e provato con Visual Studio 2022; il codice usa solo C standard (C99 in `CMakeLists.txt`) e API Win32. Il 29 dicembre 2026 è stato compilato, in Debug, anche con Visual Studio 2026 (MSVC 14.52) e con MinGW-w64 (gcc 15.2, `cmake -G "MinGW Makefiles"`): nessun avviso del compilatore e cinque test superati su cinque con entrambi. Con MinGW l'eseguibile è `build\skyline.exe` e i controlli sulla memoria dei test che si basano sulla libreria Debug di Visual C++ non sono attivi.

```
cmake -S . -B build
cmake --build build --config Release
build\Release\skyline.exe
```

Con Visual Studio si può anche aprire direttamente la cartella del progetto (*File > Apri > Cartella*): riconosce `CMakeLists.txt` da solo.

## Com'è fatto il codice

| File | Contenuto |
|---|---|
| `src/skyline.c`, `skyline.h` | La logica: lista ordinata degli edifici, calcolo della skyline e della lunghezza. Non fa input/output |
| `src/tcgraph.c`, `tcgraph.h` | La grafica in stile Turbo C, realizzata sulle API di Windows |
| `src/vista.c`, `vista.h` | Il disegno di terreno, edifici e skyline |
| `src/main.c` | Il menu e la lettura dei dati da tastiera |
| `tests/` | I test automatici |
| `CMakeLists.txt` | Compilazione: tre librerie statiche (`skyline_logica`, `tcgraph`, `skyline_vista`), il programma `skyline`, due programmi di test e i cinque test |
| `docs/` | Le cinque immagini di questa pagina |
| `LICENSE` | GNU General Public License, versione 3 |

### Come si calcola la skyline

1. Gli edifici stanno in una lista concatenata, ordinata per posizione.
2. `InserisciCoordinate` riempie un array `a[0..n]`: per ogni ascissa, l'altezza dell'edificio più alto che la copre.
3. `CalcolaSkyline` scorre l'array una volta sola e aggiunge due nodi alla skyline ogni volta che l'altezza sale o scende. La skyline è una lista di punti `(x, y)` che parte da `(0, 0)` e arriva a `(n, 0)`.
4. `LunghezzaSkyline` somma i tratti orizzontali e verticali tra un punto e il successivo.

Poiché le altezze sono campionate sulle ascisse intere, due edifici che finiscono e cominciano su ascisse consecutive (per esempio uno fino a 5 e uno da 6) risultano attaccati.

## La grafica in stile Turbo C

La versione precedente usava la libreria WinBGIm, una copia della grafica Borland per Windows: una quarantina di file estranei al progetto, tra sorgenti della libreria e file di una vecchia versione di Visual Studio. È stata tolta. Al suo posto c'è `tcgraph`, un solo file sorgente che parla direttamente con Windows (Win32 e GDI) e non ha bisogno di driver o DLL accanto all'eseguibile.

Il codice che disegna è rimasto quello di un programma Turbo C:

```c
int gdriver = DETECT, gmode;

initgraph(&gdriver, &gmode, "");
if (graphresult() != grOk) { /* errore */ }

setcolor(YELLOW);
line(0, 479, 100, 479);
outtextxy(4, 2, "Skyline");

getch();
closegraph();
```

### Funzioni disponibili

| Gruppo | Funzioni |
|---|---|
| Apertura e chiusura | `initgraph`, `closegraph`, `graphresult`, `grapherrormsg` |
| Colori | `setcolor`, `getcolor`, `setbkcolor`, `getbkcolor`, `setfillstyle` e le 16 costanti da `BLACK` a `WHITE` |
| Disegno | `line`, `rectangle`, `bar`, `putpixel`, `getpixel`, `cleardevice`, `getmaxx`, `getmaxy` |
| Testo | `outtextxy`, `textwidth`, `textheight` |
| Tastiera e console | `getch`, `kbhit`, `clrscr`, `delay` |
| Aggiunte | `setwindowtitle`, `tc_savebmp` (salva lo schermo in un file BMP) |

### Come funziona

- **Lo schermo è una bitmap in memoria.** `initgraph` crea un'immagine di 640x480 pixel (640x350 e 640x200 negli altri modi VGA). Tutte le funzioni di disegno scrivono lì, con la tavolozza a 16 colori della VGA e l'origine in alto a sinistra.
- **La finestra ha un thread suo.** Così resta viva, e si può spostare e ridimensionare, anche mentre il programma è fermo sulla console ad aspettare l'utente.
- **L'ingrandimento è a fattore intero.** Quando Windows chiede di ridisegnare la finestra, la bitmap viene copiata ingrandita 2, 3, 4 volte, senza sfumature: ogni pixel di Turbo C diventa un quadrato netto. La finestra si apre alla dimensione più grande che sta sullo schermo e tiene conto dei monitor ad alta densità di Windows 10 e 11, che altrimenti la mostrerebbero sfocata.
- **`getch` ascolta sia la finestra sia la console.** Non importa quale delle due abbia il fuoco quando si preme il tasto. Chiudere la finestra con il mouse equivale a premere `Esc`.
- **`closegraph` rilascia tutto.** Chiude la finestra, aspetta la fine del suo thread e libera bitmap, font e handle. La grafica si può aprire e chiudere quante volte si vuole.
- **Il testo** usa il carattere a punti fissi `Terminal` di Windows, senza sfumature, simile a quello del modo testo.

Differenze rispetto a Turbo C: il parametro con il percorso dei driver di `initgraph` è accettato ma ignorato; `setbkcolor` ha effetto dalla successiva `cleardevice`; `setfillstyle` conosce solo il riempimento pieno e quello vuoto.

### Come viene disegnata la città

Come nel programma originale, il terreno è l'ultima riga dello schermo e l'asse verticale è capovolto: un'altezza `y` finisce nella riga `479 - y`. Il terreno è grigio scuro, gli edifici grigio chiaro, la skyline gialla.

La stessa città dell'immagine in cima alla pagina, con gli edifici sotto la skyline (opzione 7, risposte `g` e `s`):

![Gli edifici in grigio e la skyline in giallo](docs/citta_e_skyline.png)

Se la città sta nello schermo la scala è 1:1. Se è più larga di 639 unità o più alta dello spazio disponibile, `PreparaVista` la rimpicciolisce quanto basta, separatamente in orizzontale e in verticale; la scala usata è scritta in alto. Prima le città grandi uscivano semplicemente dallo schermo. Qui sotto una città di diametro 25000 con circa 400 edifici alti fino a 30000:

![Una città di diametro 25000 rimpicciolita per stare nello schermo](docs/schermata.png)

## Gestione della memoria: errori corretti

| Errore nella versione precedente | Correzione |
|---|---|
| Un edificio rifiutato perché troppo grande lasciava il suo nodo allocato per sempre | I dati si controllano prima di allocare |
| Posizione, base o altezza negative facevano scrivere fuori dall'array delle ordinate | Valori rifiutati; gli indici sono comunque riportati dentro l'array |
| Una città più grande di 25000, o di dimensione negativa, faceva scrivere fuori dall'array | Dimensione accettata solo tra 1 e 25000 |
| Chiedere la lunghezza o il disegno della skyline prima di averla calcolata usava un puntatore nullo | Il programma avvisa e torna al menu |
| Dopo la prima visualizzazione la finestra grafica veniva chiusa e mai riaperta: i disegni successivi usavano una finestra distrutta | La grafica si apre e si chiude a ogni visualizzazione |
| Altezza massima o base massima uguali a 0 in "Citta Random" davano una divisione per zero; lo stesso con 0 iterazioni nell'esperimento | Valori rifiutati |
| Il risultato di `malloc` non era mai controllato | Se la memoria finisce l'operazione fallisce con un messaggio e non resta nulla di allocato a metà |
| Un input non numerico al menu mandava il programma in un ciclo senza fine | L'input è letto a righe e richiesto di nuovo se non è valido |
| L'eliminazione di un edificio non in testa alla lista non confrontava la base | Si confrontano posizione, base e altezza |
| Ogni nodo della skyline veniva aggiunto riscorrendo tutta la lista | Si tiene il puntatore alla coda |
| Con edifici molto alti la lunghezza poteva superare la capienza di un `long` | Altezza limitata a 30000 |

## Test

```
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

| Test | Cosa controlla |
|---|---|
| `logica` | Inserimento, eliminazione, skyline e lunghezza su casi noti e su città casuali fino a 25000. In Debug fa fallire a turno ogni allocazione e verifica che non resti memoria allocata |
| `grafica` | Apre davvero la finestra, disegna e rilegge i pixel; simula tasti e chiusura della finestra; apre e chiude la grafica 60 volte verificando che non crescano oggetti GDI, finestre e handle |
| `programma` | Esegue il programma vero con i comandi di `tests/programma_input.txt` al posto della tastiera, passando per tutte le opzioni del menu |
| `programma_input_interrotto` | Verifica che il programma esca pulito se l'input finisce a metà di un'operazione |
| `programma_interrotto_ovunque` | Ripete il test `programma` fermando l'input dopo ogni riga: il programma deve uscire senza errori e senza memoria allocata in ognuno degli 81 punti, anche con la finestra grafica aperta o a metà esperimento |

Durante i test la finestra grafica compare a schermo più volte, per qualche secondo.

L'esecuzione del 30 dicembre 2026 sulla build MinGW (gcc 15.2), cinque test superati su cinque:

<img src="docs/ctest.png" alt="Output di ctest: 5 test superati su 5" width="560">

### Quando viene liberata la memoria

- **Uscita con l'opzione 0**: `main` dealloca la skyline e la lista degli edifici.
- **Fine dell'input** (per esempio quando i comandi arrivano da un file): `Termina` chiude la grafica se è aperta, dealloca le due liste ed esce.
- **Chiusura della finestra grafica**, con un tasto o con il mouse: `closegraph` rilascia bitmap, font, thread e handle; la città resta in memoria perché si torna al menu.
- **Nuova città, nuova skyline, nuova iterazione dell'esperimento**: le liste precedenti vengono deallocate prima di crearne di nuove.
- **Chiusura della console o Ctrl+C**: Windows termina il processo e ne recupera tutta la memoria; in questo caso il codice di deallocazione del programma non viene eseguito.

Le compilazioni Debug con Visual Studio elencano alla fine ogni blocco di memoria non liberato, ed è su questo elenco che si basano i test del programma: conviene quindi eseguirli in Debug. Per cercare anche scritture fuori dai blocchi e uso di memoria già liberata si può compilare con AddressSanitizer:

```
cmake -S . -B build-asan -DSKYLINE_ASAN=ON
cmake --build build-asan --config Debug
ctest --test-dir build-asan -C Debug --output-on-failure
```

(da un "Developer Command Prompt" di Visual Studio, che mette nel `PATH` la DLL di AddressSanitizer).

## Traccia originale del progetto

Il testo qui sotto è la consegna originale, in italiano come è stata distribuita; non è tradotto.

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
