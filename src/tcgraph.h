/*
 * tcgraph.h - Grafica in stile Turbo C per Windows 10 e 11
 *
 * Mette a disposizione le funzioni che in Turbo C stavano in <graphics.h> e
 * <conio.h> (initgraph, line, setcolor, closegraph, getch, clrscr, ...) con
 * gli stessi nomi e lo stesso significato, ma realizzate direttamente sulle
 * API di Windows (Win32 + GDI): non serve nessuna libreria esterna e nessun
 * driver grafico da tenere accanto all'eseguibile.
 *
 * Lo "schermo" e' quello della VGA di Turbo C: 640x480 pixel, 16 colori,
 * origine in alto a sinistra con l'asse y rivolto verso il basso. Viene
 * mostrato in una normale finestra di Windows, ingrandito di un fattore
 * intero cosi' che i pixel restino netti anche sui monitor ad alta densita'.
 */
#ifndef TCGRAPH_H
#define TCGRAPH_H

#ifdef __cplusplus
extern "C" {
#endif

/* I 16 colori di Turbo C */
enum COLORS {
	BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHTGRAY,
	DARKGRAY, LIGHTBLUE, LIGHTGREEN, LIGHTCYAN, LIGHTRED, LIGHTMAGENTA,
	YELLOW, WHITE
};

/* Driver e modi grafici accettati da initgraph */
#define DETECT 0                /* scelta automatica: VGA, VGAHI */
#define VGA    9
#define VGALO  0                /* 640x200 */
#define VGAMED 1                /* 640x350 */
#define VGAHI  2                /* 640x480 */

/* Valori ritornati da graphresult */
enum graphics_errors {
	grOk             =  0,
	grNoInitGraph    = -1,      /* grafica non inizializzata           */
	grNotDetected    = -2,      /* impossibile aprire la finestra      */
	grNoLoadMem      = -5,      /* memoria insufficiente               */
	grInvalidMode    = -10,     /* driver o modo grafico non supportato */
	grError          = -11      /* errore generico                     */
};

/* Riempimenti accettati da setfillstyle */
#define EMPTY_FILL 0            /* riempie con il colore di sfondo */
#define SOLID_FILL 1            /* riempie con il colore indicato  */

/* --- apertura e chiusura ------------------------------------------------ */

/* Apre la finestra grafica. Con *graphdriver == DETECT sceglie VGA/VGAHI e
   scrive in *graphdriver e *graphmode i valori usati. pathtodriver e'
   accettato per compatibilita' con Turbo C ma non serve (non ci sono driver
   da caricare). L'esito si legge con graphresult(). */
void initgraph(int* graphdriver, int* graphmode, const char* pathtodriver);

/* Chiude la finestra e rilascia tutte le risorse. Si puo' chiamare anche
   se la grafica non e' aperta, e si puo' riaprire con initgraph. */
void closegraph(void);

/* Ritorna l'esito dell'ultima operazione grafica fallita e lo riporta a
   grOk, come in Turbo C. */
int graphresult(void);
const char* grapherrormsg(int errorcode);

/* --- disegno ------------------------------------------------------------ */

void cleardevice(void);             /* riempie lo schermo col colore di sfondo */
void setcolor(int color);           /* colore di linee e testo                 */
int  getcolor(void);
void setbkcolor(int color);         /* colore usato da cleardevice             */
int  getbkcolor(void);
void setfillstyle(int pattern, int color);
int  getmaxx(void);                 /* 639 */
int  getmaxy(void);                 /* 479 in VGAHI */
void putpixel(int x, int y, int color);
int  getpixel(int x, int y);        /* colore (0..15) del pixel */
void line(int x1, int y1, int x2, int y2);          /* estremi compresi */
void rectangle(int left, int top, int right, int bottom);
void bar(int left, int top, int right, int bottom); /* rettangolo pieno */
void outtextxy(int x, int y, const char* textstring);
int  textwidth(const char* textstring);
int  textheight(const char* textstring);

/* --- tastiera e console (come <conio.h> di Turbo C) --------------------- */

/* Attende un tasto e lo ritorna senza mostrarlo. Se la finestra grafica e'
   aperta accetta il tasto sia dalla finestra sia dalla console: l'utente non
   deve preoccuparsi di quale delle due ha il fuoco. Per i tasti speciali
   (frecce, tasti funzione) ritorna 0 e alla chiamata successiva il codice
   del tasto, come in Turbo C. Chiudere la finestra con il mouse equivale a
   premere Esc (27). Se l'input del programma non e' una console legge un
   carattere dallo standard input (EOF alla fine). */
int  tc_getch(void);
int  tc_kbhit(void);                /* 1 se c'e' un tasto in attesa */
void clrscr(void);                  /* pulisce la console           */
void delay(unsigned milliseconds);

#ifndef TCGRAPH_NO_CONIO_NAMES
#define getch tc_getch              /* i nomi di Turbo C */
#define kbhit tc_kbhit
#endif

/* --- estensioni (non presenti in Turbo C) ------------------------------- */

void  setwindowtitle(const char* title);  /* titolo della finestra grafica  */
int   tc_savebmp(const char* filename);   /* salva lo schermo: 1 se riesce  */
void* tc_window(void);                    /* HWND della finestra, o NULL    */
int   tc_windowclosed(void);              /* 1 se l'utente l'ha chiusa      */

#ifdef __cplusplus
}
#endif

#endif /* TCGRAPH_H */
