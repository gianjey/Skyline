/*
 * test_grafica.c - Test della grafica in stile Turbo C (tcgraph.c, vista.c)
 *
 * Apre davvero la finestra grafica, disegna, rilegge i pixel con getpixel,
 * simula i tasti e la chiusura della finestra e controlla che aprire e
 * chiudere la grafica molte volte non consumi risorse di Windows.
 *
 * Uso:  test_grafica [cartella]
 *       Se e' indicata una cartella vi salva le schermate in formato BMP.
 *       Con la variabile d'ambiente SKYLINE_TEST_PAUSA=millisecondi lascia
 *       la finestra aperta per quel tempo, per poterla guardare.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tcgraph.h"
#include "vista.h"

#if defined(_MSC_VER) && defined(_DEBUG) && !defined(__SANITIZE_ADDRESS__)
#include <crtdbg.h>
#define CONTROLLO_HEAP 1
#else
#define CONTROLLO_HEAP 0
#endif

static int falliti = 0, eseguiti = 0;
static const char* cartella = NULL;

#define VERIFICA(condizione) do { \
		++eseguiti; \
		if (!(condizione)) { \
			++falliti; \
			printf("FALLITO %s:%d  %s\n", __FILE__, __LINE__, #condizione); \
		} \
	} while (0)

static void Apri(void)
{
	int gdriver = DETECT, gmode = 0;

	initgraph(&gdriver, &gmode, "");
	VERIFICA(graphresult() == grOk);
	VERIFICA(gdriver == VGA && gmode == VGAHI);
}

static void Schermata(const char* nome)
{
	char percorso[512];
	const char* pausa = getenv("SKYLINE_TEST_PAUSA");

	if (cartella != NULL) {
		sprintf(percorso, "%.400s/%s.bmp", cartella, nome);
		VERIFICA(tc_savebmp(percorso));
	}
	if (pausa != NULL)
		delay((unsigned)atoi(pausa));
}

/* Conta i pixel del rettangolo che non hanno il colore indicato. */
static int PixelDiversi(int sinistra, int alto, int destra, int basso, int colore)
{
	int x, y, quanti = 0;

	for (y = alto; y <= basso; ++y)
		for (x = sinistra; x <= destra; ++x)
			if (getpixel(x, y) != colore)
				++quanti;
	return quanti;
}

static void TestSenzaGrafica(void)
{
	/* disegnare a grafica chiusa non deve fare danni: solo segnalare l'errore */
	VERIFICA(graphresult() == grOk);
	line(0, 0, 10, 10);
	VERIFICA(graphresult() == grNoInitGraph);
	VERIFICA(graphresult() == grOk);                /* l'errore si legge una volta */
	cleardevice();
	putpixel(1, 1, RED);
	rectangle(0, 0, 5, 5);
	bar(0, 0, 5, 5);
	outtextxy(0, 0, "testo");
	VERIFICA(getpixel(1, 1) == 0);
	VERIFICA(textwidth("testo") == 0 && textheight("testo") == 0);
	VERIFICA(getmaxx() == 0 && getmaxy() == 0);
	VERIFICA(tc_window() == NULL && !tc_windowclosed());
	VERIFICA(tc_savebmp("non_usato.bmp") == 0);
	VERIFICA(graphresult() == grNoInitGraph);
	closegraph();                                   /* chiudere senza aver aperto */
	closegraph();
	VERIFICA(strlen(grapherrormsg(grNoInitGraph)) > 0 && strlen(grapherrormsg(-99)) > 0);
}

static void TestModi(void)
{
	int gdriver, gmode;

	gdriver = VGA; gmode = VGAMED;
	initgraph(&gdriver, &gmode, NULL);
	VERIFICA(graphresult() == grOk);
	VERIFICA(getmaxx() == 639 && getmaxy() == 349);
	closegraph();

	gdriver = VGA; gmode = VGALO;
	initgraph(&gdriver, &gmode, NULL);
	VERIFICA(graphresult() == grOk);
	VERIFICA(getmaxy() == 199);

	gdriver = VGA; gmode = VGAHI;                   /* riaprire senza closegraph */
	initgraph(&gdriver, &gmode, NULL);
	VERIFICA(graphresult() == grOk);
	VERIFICA(getmaxy() == 479);
	closegraph();

	gdriver = 3; gmode = 0;                         /* driver inesistente */
	initgraph(&gdriver, &gmode, NULL);
	VERIFICA(graphresult() == grInvalidMode);
	VERIFICA(tc_window() == NULL);
	gdriver = VGA; gmode = 7;                       /* modo inesistente */
	initgraph(&gdriver, &gmode, NULL);
	VERIFICA(graphresult() == grInvalidMode);
	closegraph();

	/* richiesta non valida a grafica aperta: la grafica viene chiusa, */
	/* senza lasciare la finestra o le sue risorse in giro             */
	Apri();
	gdriver = VGA; gmode = 7;
	initgraph(&gdriver, &gmode, NULL);
	VERIFICA(graphresult() == grInvalidMode);
	VERIFICA(tc_window() == NULL && getmaxx() == 0);
	VERIFICA(FindWindowA("TcGraphFinestra", NULL) == NULL);

	initgraph(NULL, NULL, NULL);                    /* puntatori nulli: VGAHI */
	VERIFICA(graphresult() == grOk && getmaxy() == 479);
	closegraph();
}

static void TestPrimitive(void)
{
	int colore;

	Apri();
	VERIFICA(tc_window() != NULL && IsWindow((HWND)tc_window()));
	VERIFICA(getmaxx() == 639 && getmaxy() == 479);
	VERIFICA(PixelDiversi(0, 0, 639, 479, BLACK) == 0);             /* schermo nero */
	VERIFICA(getcolor() == WHITE && getbkcolor() == BLACK);

	/* linee: gli estremi sono compresi, come in Turbo C */
	setcolor(YELLOW);
	line(10, 10, 20, 10);
	VERIFICA(getpixel(10, 10) == YELLOW && getpixel(20, 10) == YELLOW);
	VERIFICA(getpixel(9, 10) == BLACK && getpixel(21, 10) == BLACK);
	line(30, 30, 30, 20);                                           /* verso l'alto */
	VERIFICA(getpixel(30, 30) == YELLOW && getpixel(30, 20) == YELLOW);
	VERIFICA(getpixel(30, 19) == BLACK && getpixel(30, 31) == BLACK);
	line(40, 40, 40, 40);                                           /* un punto solo */
	VERIFICA(getpixel(40, 40) == YELLOW);
	setcolor(LIGHTRED);
	line(50, 50, 60, 60);                                           /* diagonale */
	VERIFICA(getpixel(50, 50) == LIGHTRED && getpixel(55, 55) == LIGHTRED && getpixel(60, 60) == LIGHTRED);

	/* i 16 colori */
	for (colore = 0; colore < 16; ++colore) {
		putpixel(100 + colore, 5, colore);
		VERIFICA(getpixel(100 + colore, 5) == colore);
	}
	setcolor(16 + GREEN);                                           /* fuori 0..15 */
	VERIFICA(getcolor() == GREEN);

	/* rettangoli */
	rectangle(100, 100, 120, 110);
	VERIFICA(getpixel(100, 100) == GREEN && getpixel(120, 100) == GREEN);
	VERIFICA(getpixel(100, 110) == GREEN && getpixel(120, 110) == GREEN);
	VERIFICA(getpixel(110, 105) == BLACK);                          /* vuoto dentro */
	setfillstyle(SOLID_FILL, CYAN);
	bar(200, 100, 220, 110);
	VERIFICA(PixelDiversi(200, 100, 220, 110, CYAN) == 0);
	VERIFICA(getpixel(199, 100) == BLACK && getpixel(221, 110) == BLACK && getpixel(200, 111) == BLACK);
	bar(260, 110, 240, 100);                                        /* angoli scambiati */
	VERIFICA(PixelDiversi(240, 100, 260, 110, CYAN) == 0);

	/* testo */
	setcolor(WHITE);
	outtextxy(300, 200, "Skyline");
	VERIFICA(textwidth("Skyline") > 0 && textheight("Skyline") > 0);
	VERIFICA(PixelDiversi(300, 200, 300 + textwidth("Skyline"), 200 + textheight("Skyline"), BLACK) > 20);
	outtextxy(0, 0, NULL);
	outtextxy(0, 300, "");

	/* fuori dallo schermo: viene tagliato, senza scrivere fuori dalla bitmap */
	setcolor(MAGENTA);
	line(-5000, 400, 5000, 400);
	VERIFICA(getpixel(0, 400) == MAGENTA && getpixel(639, 400) == MAGENTA);
	line(-100000, -100000, 100000, 100000);
	line(700, 500, 900, 9000);
	putpixel(-1, -1, RED);
	putpixel(640, 480, RED);
	putpixel(100000, 100000, RED);
	bar(-50, -50, 5000, -10);
	rectangle(-10, -10, 2000, 2000);
	outtextxy(-300, 5000, "fuori");
	VERIFICA(getpixel(-1, 0) == 0 && getpixel(640, 0) == 0 && getpixel(0, 480) == 0);
	VERIFICA(graphresult() == grOk);
	Schermata("primitive");

	/* salvataggio che non riesce: deve solo ritornare 0 */
	VERIFICA(tc_savebmp("Z:/cartella/che/non/esiste/schermo.bmp") == 0);
	VERIFICA(tc_savebmp(NULL) == 0);

	/* cleardevice usa il colore di sfondo */
	setbkcolor(BLUE);
	cleardevice();
	VERIFICA(PixelDiversi(0, 0, 639, 479, BLUE) == 0);
	setfillstyle(EMPTY_FILL, RED);
	bar(0, 0, 10, 10);
	VERIFICA(getpixel(5, 5) == BLUE);
	closegraph();
	VERIFICA(tc_window() == NULL);
}

static void TestTastiera(void)
{
	HWND hwnd;

	Apri();
	hwnd = (HWND)tc_window();
	VERIFICA(!tc_kbhit());

	PostMessageA(hwnd, WM_CHAR, 'g', 0);            /* un tasto normale */
	VERIFICA(tc_getch() == 'g');
	PostMessageA(hwnd, WM_CHAR, 'a', 0);            /* piu' tasti in coda */
	PostMessageA(hwnd, WM_CHAR, 'b', 0);
	PostMessageA(hwnd, WM_CHAR, 13, 0);
	VERIFICA(tc_getch() == 'a' && tc_getch() == 'b' && tc_getch() == 13);
	VERIFICA(!tc_kbhit());

	/* tasto speciale: prima 0, poi il codice del tasto (freccia sinistra) */
	PostMessageA(hwnd, WM_KEYDOWN, VK_LEFT, (LPARAM)0x4B << 16);
	VERIFICA(tc_getch() == 0);
	VERIFICA(tc_kbhit());
	VERIFICA(tc_getch() == 0x4B);

	/* il titolo si puo' cambiare a finestra aperta */
	{
		char titolo[64];
		setwindowtitle("Prova titolo");
		GetWindowTextA(hwnd, titolo, sizeof titolo);
		VERIFICA(strcmp(titolo, "Prova titolo") == 0);
		setwindowtitle(NULL);
	}

	/* l'utente chiude la finestra con il mouse: vale come Esc, e il
	   programma puo' continuare a disegnare senza andare in errore */
	VERIFICA(!tc_windowclosed());
	PostMessageA(hwnd, WM_CLOSE, 0, 0);
	VERIFICA(tc_getch() == 27);
	VERIFICA(tc_windowclosed());
	VERIFICA(tc_window() == NULL);
	setcolor(WHITE);
	line(0, 0, 100, 100);
	cleardevice();
	outtextxy(10, 10, "finestra chiusa");
	VERIFICA(graphresult() == grOk);
	closegraph();
	VERIFICA(!tc_windowclosed());
}

static void TestVista(void)
{
	PUNTEDIFICIO lista = NULL;
	PUNTSKYLINE  sky;
	VISTA vista;
	static int a[MAX + 1];
	int   n = 100;

	Apri();

	/* citta' piccola: scala 1:1, terreno sull'ultima riga, come l'originale */
	InserimentoEdificio(&lista, n, 10, 20, 50);
	InserimentoEdificio(&lista, n, 60, 5, 80);
	vista = PreparaVista(n, AltezzaMassima(lista));
	VERIFICA(vista.numX == 1 && vista.denX == 1 && vista.numY == 1 && vista.denY == 1);
	VERIFICA(vista.base == 479);
	VERIFICA(VistaX(&vista, 0) == 0 && VistaX(&vista, 100) == 100);
	VERIFICA(VistaY(&vista, 0) == 479 && VistaY(&vista, 80) == 399);

	DisegnaIntestazione(&vista, "Citta' e skyline");
	DisegnaTerreno(&vista);
	VERIFICA(getpixel(0, 479) == DARKGRAY && getpixel(50, 479) == DARKGRAY && getpixel(100, 479) == DARKGRAY);
	VERIFICA(getpixel(101, 479) == BLACK);
	DisegnaCitta(lista, &vista);
	VERIFICA(getpixel(10, 450) == LIGHTGRAY);       /* lato sinistro */
	VERIFICA(getpixel(20, 429) == LIGHTGRAY);       /* tetto         */
	VERIFICA(getpixel(30, 450) == LIGHTGRAY);       /* lato destro   */
	VERIFICA(getpixel(20, 450) == BLACK);           /* interno vuoto */
	VERIFICA(getpixel(60, 399) == LIGHTGRAY && getpixel(65, 399) == LIGHTGRAY);
	VERIFICA(getpixel(20, 428) == BLACK);

	CostruisciCitta(n, a);
	InserisciCoordinate(a, n, lista);
	sky = CalcolaSkyline(a, n);
	VERIFICA(AltezzaMassimaSkyline(sky) == 80);
	DisegnaSkyline(sky, &vista);
	VERIFICA(getpixel(5, 479) == YELLOW);           /* terreno prima dell'edificio */
	VERIFICA(getpixel(10, 450) == YELLOW && getpixel(20, 429) == YELLOW && getpixel(30, 450) == YELLOW);
	VERIFICA(getpixel(45, 479) == YELLOW);          /* terreno tra i due edifici */
	VERIFICA(getpixel(60, 420) == YELLOW && getpixel(62, 399) == YELLOW && getpixel(65, 420) == YELLOW);
	VERIFICA(getpixel(100, 479) == YELLOW && getpixel(101, 479) == BLACK);
	VERIFICA(getpixel(20, 450) == BLACK);
	Schermata("citta_piccola");
	LiberaSkyline(&sky);
	LiberaEdifici(&lista);

	/* skyline non calcolata e citta' vuota: non devono dare errore */
	cleardevice();
	DisegnaSkyline(NULL, &vista);
	DisegnaCitta(NULL, &vista);
	VERIFICA(AltezzaMassimaSkyline(NULL) == 0);
	VERIFICA(PixelDiversi(0, 0, 639, 479, BLACK) == 0);

	/* citta' grande quanto il massimo: viene rimpicciolita e sta nello schermo */
	n = MAX;
	srand(2003);
	VERIFICA(CittaRandom(&lista, 400, n, ALTEZZA_MAX, 1500) == SKY_OK);
	VERIFICA(InserimentoEdificio(&lista, n, 0, 300, ALTEZZA_MAX) == SKY_OK);
	VERIFICA(InserimentoEdificio(&lista, n, n - 300, 300, ALTEZZA_MAX) == SKY_OK);
	CostruisciCitta(n, a);
	InserisciCoordinate(a, n, lista);
	sky = CalcolaSkyline(a, n);
	vista = PreparaVista(n, AltezzaMassima(lista));
	VERIFICA(VistaX(&vista, 0) == 0 && VistaX(&vista, n) == 639);
	VERIFICA(VistaY(&vista, 0) == 479 && VistaY(&vista, ALTEZZA_MAX) == VISTA_MARGINE_ALTO);
	DisegnaTerreno(&vista);
	DisegnaCitta(lista, &vista);
	DisegnaSkyline(sky, &vista);
	VERIFICA(PixelDiversi(0, 0, 639, VISTA_MARGINE_ALTO - 1, BLACK) == 0);  /* sotto il margine */
	VERIFICA(getpixel(0, VISTA_MARGINE_ALTO) == YELLOW);                    /* edificio piu' alto */
	VERIFICA(getpixel(639, VISTA_MARGINE_ALTO) == YELLOW);
	VERIFICA(getpixel(0, 479) == YELLOW && getpixel(639, 479) == YELLOW);
	DisegnaIntestazione(&vista, "Citta' e skyline");
	VERIFICA(graphresult() == grOk);
	Schermata("citta_grande");
	LiberaSkyline(&sky);
	LiberaEdifici(&lista);
	closegraph();
}

/* Aprire e chiudere la grafica molte volte non deve consumare risorse:
   oggetti GDI (bitmap, font, DC), oggetti USER (finestre) e handle. */
static void TestRisorse(void)
{
	HANDLE processo = GetCurrentProcess();
	DWORD  gdiPrima, userPrima, handlePrima = 0, gdiDopo, userDopo, handleDopo = 0;
	int    giro;

	for (giro = 0; giro < 3; ++giro) {              /* riscaldamento */
		Apri();
		outtextxy(10, 10, "riscaldamento");
		closegraph();
	}
	gdiPrima = GetGuiResources(processo, GR_GDIOBJECTS);
	userPrima = GetGuiResources(processo, GR_USEROBJECTS);
	GetProcessHandleCount(processo, &handlePrima);

	for (giro = 0; giro < 60; ++giro) {
		Apri();
		setcolor(giro % 16);
		line(0, 0, 639, 479);
		outtextxy(10, 10, "apri e chiudi");
		bar(100, 100, 200, 200);
		if (giro % 3 == 0) {                        /* a volte la chiude l'utente */
			PostMessageA((HWND)tc_window(), WM_CLOSE, 0, 0);
			VERIFICA(tc_getch() == 27);
		}
		else if (giro % 3 == 1) {
			PostMessageA((HWND)tc_window(), WM_CHAR, 'x', 0);
			VERIFICA(tc_getch() == 'x');
		}
		closegraph();
	}
	gdiDopo = GetGuiResources(processo, GR_GDIOBJECTS);
	userDopo = GetGuiResources(processo, GR_USEROBJECTS);
	GetProcessHandleCount(processo, &handleDopo);

	printf("  60 aperture: oggetti GDI %lu -> %lu, USER %lu -> %lu, handle %lu -> %lu\n",
	       (unsigned long)gdiPrima, (unsigned long)gdiDopo, (unsigned long)userPrima,
	       (unsigned long)userDopo, (unsigned long)handlePrima, (unsigned long)handleDopo);
	VERIFICA(gdiDopo <= gdiPrima + 2);
	VERIFICA(userDopo <= userPrima + 2);
	VERIFICA(handleDopo <= handlePrima + 8);
}

int main(int argc, char** argv)
{
#if CONTROLLO_HEAP
	_CrtMemState prima, dopo, differenza;

	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_ALWAYS_DF);
	_CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
	_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
	_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
	setvbuf(stdout, NULL, _IONBF, 0);
	if (argc > 1)
		cartella = argv[1];
#if CONTROLLO_HEAP
	_CrtMemCheckpoint(&prima);
#endif

	TestSenzaGrafica();
	TestModi();
	TestPrimitive();
	TestTastiera();
	TestVista();
	TestRisorse();

#if CONTROLLO_HEAP
	VERIFICA(_CrtCheckMemory());
	_CrtMemCheckpoint(&dopo);
	if (_CrtMemDifference(&differenza, &prima, &dopo) && differenza.lCounts[_NORMAL_BLOCK] != 0) {
		VERIFICA(!"memoria non deallocata");
		_CrtMemDumpAllObjectsSince(&prima);
	}
	printf("  controllo dell'heap di debug: attivo\n");
#endif

	printf("test_grafica: %d verifiche, %d fallite\n", eseguiti, falliti);
	return falliti == 0 ? 0 : 1;
}
