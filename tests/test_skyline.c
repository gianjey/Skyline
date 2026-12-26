/*
 * test_skyline.c - Test della logica del progetto (skyline.c)
 *
 * Controlla inserimento ed eliminazione degli edifici, il calcolo della
 * skyline e della sua lunghezza e, soprattutto, la gestione della memoria:
 * nessun blocco deve restare allocato e il programma deve comportarsi bene
 * anche quando la memoria finisce.
 */
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "skyline.h"

/* I controlli sulla memoria usano l'heap di debug di Visual C++ */
#if defined(_MSC_VER) && defined(_DEBUG) && !defined(__SANITIZE_ADDRESS__)
#include <crtdbg.h>
#define CONTROLLO_HEAP 1
#else
#define CONTROLLO_HEAP 0
#endif

static int falliti = 0, eseguiti = 0;

#define VERIFICA(condizione) do { \
		++eseguiti; \
		if (!(condizione)) { \
			++falliti; \
			printf("FALLITO %s:%d  %s\n", __FILE__, __LINE__, #condizione); \
		} \
	} while (0)

static int a[MAX + 1];

/* Confronta la skyline con un elenco di coppie x,y. */
static int SkylineUguale(PUNTSKYLINE sky, const long attesi[], int quanti)
{
	int i;

	for (i = 0; i < quanti; ++i, sky = sky->prox)
		if (sky == NULL || sky->x != attesi[2 * i] || sky->y != attesi[2 * i + 1])
			return 0;
	return sky == NULL;
}

static PUNTSKYLINE Calcola(PUNTEDIFICIO lista, int n)
{
	CostruisciCitta(n, a);
	InserisciCoordinate(a, n, lista);
	return CalcolaSkyline(a, n);
}

static void TestInserimento(void)
{
	PUNTEDIFICIO lista = NULL, p;

	VERIFICA(InserimentoEdificio(&lista, 100, 50, 10, 5) == SKY_OK);
	VERIFICA(InserimentoEdificio(&lista, 100, 10, 10, 6) == SKY_OK);  /* in testa  */
	VERIFICA(InserimentoEdificio(&lista, 100, 90, 10, 7) == SKY_OK);  /* in coda   */
	VERIFICA(InserimentoEdificio(&lista, 100, 30, 10, 8) == SKY_OK);  /* in mezzo  */
	VERIFICA(InserimentoEdificio(&lista, 100, 30, 20, 9) == SKY_OK);  /* stessa x  */
	VERIFICA(InserimentoEdificio(&lista, 100, 0, 100, 1) == SKY_OK);  /* tutta la citta' */
	VERIFICA(NumeroEdifici(lista) == 6);
	VERIFICA(AltezzaMassima(lista) == 9);
	for (p = lista; p != NULL && p->prox != NULL; p = p->prox)
		VERIFICA(p->x <= p->prox->x);                                 /* ordinata  */

	/* edifici da rifiutare: la lista non deve cambiare */
	VERIFICA(InserimentoEdificio(&lista, 100, 95, 10, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, -1, 10, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, 10, 0, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, 10, -3, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, 10, 10, 0) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, 10, 10, -4) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, 10, 10, ALTEZZA_MAX + 1) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, INT_MAX, INT_MAX, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 100, 1, INT_MAX, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, 0, 0, 1, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(&lista, MAX + 1, 0, 1, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(InserimentoEdificio(NULL, 100, 0, 1, 5) == SKY_ERR_PARAMETRI);
	VERIFICA(NumeroEdifici(lista) == 6);

	LiberaEdifici(&lista);
	VERIFICA(lista == NULL);
	LiberaEdifici(&lista);          /* due volte: non deve succedere nulla */
	LiberaEdifici(NULL);
	VERIFICA(NumeroEdifici(NULL) == 0 && AltezzaMassima(NULL) == 0);
}

static void TestEliminazione(void)
{
	PUNTEDIFICIO lista = NULL;

	VERIFICA(EliminazioneEdificio(&lista, 1, 1, 1) == 0);             /* lista vuota */
	VERIFICA(EliminazioneEdificio(NULL, 1, 1, 1) == 0);
	InserimentoEdificio(&lista, 100, 10, 5, 5);
	InserimentoEdificio(&lista, 100, 20, 5, 6);
	InserimentoEdificio(&lista, 100, 20, 8, 6);                       /* cambia solo la base */
	InserimentoEdificio(&lista, 100, 30, 5, 7);
	InserimentoEdificio(&lista, 100, 40, 5, 8);

	VERIFICA(EliminazioneEdificio(&lista, 99, 1, 1) == 0);            /* assente */
	VERIFICA(EliminazioneEdificio(&lista, 20, 5, 9) == 0);            /* altezza diversa */
	VERIFICA(EliminazioneEdificio(&lista, 20, 9, 6) == 0);            /* base diversa */
	VERIFICA(NumeroEdifici(lista) == 5);
	VERIFICA(EliminazioneEdificio(&lista, 20, 8, 6) == 1);            /* in mezzo, base 8 */
	VERIFICA(EliminazioneEdificio(&lista, 20, 8, 6) == 0);            /* gia' eliminato */
	VERIFICA(EliminazioneEdificio(&lista, 10, 5, 5) == 1);            /* la testa */
	VERIFICA(EliminazioneEdificio(&lista, 40, 5, 8) == 1);            /* la coda  */
	VERIFICA(NumeroEdifici(lista) == 2);
	VERIFICA(lista != NULL && lista->x == 20 && lista->Dx == 5);
	VERIFICA(EliminazioneEdificio(&lista, 20, 5, 6) == 1);
	VERIFICA(EliminazioneEdificio(&lista, 30, 5, 7) == 1);            /* l'ultimo rimasto */
	VERIFICA(lista == NULL);
}

static void TestSkyline(void)
{
	PUNTEDIFICIO lista = NULL;
	PUNTSKYLINE  sky;

	/* citta' vuota: solo il terreno */
	{
		static const long attesi[] = { 0,0, 10,0 };
		sky = Calcola(lista, 10);
		VERIFICA(SkylineUguale(sky, attesi, 2));
		VERIFICA(LunghezzaSkyline(sky, 10) == 10);
		LiberaSkyline(&sky);
	}
	/* un edificio in mezzo */
	{
		static const long attesi[] = { 0,0, 2,0, 2,5, 5,5, 5,0, 10,0 };
		InserimentoEdificio(&lista, 10, 2, 3, 5);
		sky = Calcola(lista, 10);
		VERIFICA(SkylineUguale(sky, attesi, 6));
		VERIFICA(LunghezzaSkyline(sky, 10) == 20);
		LiberaSkyline(&sky);
		LiberaEdifici(&lista);
	}
	/* edifici sui due bordi della citta' */
	{
		static const long attesi[] = { 0,0, 0,3, 2,3, 2,0, 8,0, 8,4, 10,4, 10,0 };
		InserimentoEdificio(&lista, 10, 0, 2, 3);
		InserimentoEdificio(&lista, 10, 8, 2, 4);
		sky = Calcola(lista, 10);
		VERIFICA(SkylineUguale(sky, attesi, 8));
		VERIFICA(LunghezzaSkyline(sky, 10) == 24);
		LiberaSkyline(&sky);
		LiberaEdifici(&lista);
	}
	/* edifici sovrapposti, e uno nascosto dietro gli altri */
	{
		static const long attesi[] = { 0,0, 1,0, 1,3, 3,3, 3,6, 7,6, 7,0, 10,0 };
		InserimentoEdificio(&lista, 10, 1, 4, 3);
		InserimentoEdificio(&lista, 10, 3, 4, 6);
		InserimentoEdificio(&lista, 10, 4, 2, 2);
		sky = Calcola(lista, 10);
		VERIFICA(SkylineUguale(sky, attesi, 8));
		VERIFICA(LunghezzaSkyline(sky, 10) == 22);
		LiberaSkyline(&sky);
		LiberaEdifici(&lista);
	}
	/* un edificio largo quanto la citta' piu' piccola possibile */
	{
		static const long attesi[] = { 0,0, 0,9, 1,9, 1,0 };
		InserimentoEdificio(&lista, 1, 0, 1, 9);
		sky = Calcola(lista, 1);
		VERIFICA(SkylineUguale(sky, attesi, 4));
		VERIFICA(LunghezzaSkyline(sky, 1) == 19);
		LiberaSkyline(&sky);
		LiberaEdifici(&lista);
	}

	/* casi limite: non devono mandare in errore il programma */
	VERIFICA(LunghezzaSkyline(NULL, 10) == 0);
	VERIFICA(CalcolaSkyline(a, 0) == NULL);
	VERIFICA(CalcolaSkyline(a, MAX + 1) == NULL);
	VERIFICA(CalcolaSkyline(NULL, 10) == NULL);
	LiberaSkyline(NULL);
	VERIFICA(CostruisciCitta(-5, a) == 1);
	VERIFICA(CostruisciCitta(MAX + 100, a) == MAX);
	VERIFICA(CostruisciCitta(300, a) == 300);
}

/* Controlla una skyline qualunque: parte da (0,0), arriva a (n,0), le
   ascisse non tornano mai indietro, ogni tratto e' orizzontale o verticale
   e sopra ogni ascissa passa all'altezza dell'edificio piu' alto. */
static void ControllaSkyline(PUNTSKYLINE sky, PUNTEDIFICIO lista, int n)
{
	static int coperta[MAX + 1];
	PUNTSKYLINE p, ultimo = sky;
	PUNTEDIFICIO e;
	long somma = 0;
	int  x, corretta = 1, ordinata = 1, dritta = 1;

	VERIFICA(sky != NULL);
	if (sky == NULL)
		return;
	VERIFICA(sky->x == 0 && sky->y == 0);

	for (x = 0; x <= n; ++x)
		coperta[x] = 0;
	for (e = lista; e != NULL; e = e->prox)
		for (x = e->x; x <= e->x + e->Dx; ++x)
			if (coperta[x] < e->Dy)
				coperta[x] = e->Dy;

	for (p = sky; p->prox != NULL; p = p->prox) {
		if (p->prox->x < p->x)
			ordinata = 0;
		if (p->prox->x != p->x && p->prox->y != p->y)
			dritta = 0;
		if (p->prox->x != p->x) {                   /* tratto orizzontale */
			somma += p->prox->x - p->x;
			/* gli estremi appartengono anche ai tratti verticali vicini */
			for (x = (int)p->x + 1; x < (int)p->prox->x; ++x)
				if (coperta[x] != p->y)
					corretta = 0;
		}
		else
			somma += labs(p->prox->y - p->y);
		ultimo = p->prox;
	}
	VERIFICA(ordinata);
	VERIFICA(dritta);
	VERIFICA(corretta);
	VERIFICA(ultimo->x == n && ultimo->y == 0);
	VERIFICA(LunghezzaSkyline(sky, n) == somma);
}

static void TestCittaRandom(void)
{
	PUNTEDIFICIO lista = NULL, p;
	PUNTSKYLINE  sky;
	int giro, n, dentro;

	/* parametri non validi: prima davano una divisione per zero */
	VERIFICA(CittaRandom(&lista, 10, 100, 0, 10) == SKY_ERR_PARAMETRI);
	VERIFICA(CittaRandom(&lista, 10, 100, 10, 0) == SKY_ERR_PARAMETRI);
	VERIFICA(CittaRandom(&lista, 10, 100, 10, 101) == SKY_ERR_PARAMETRI);
	VERIFICA(CittaRandom(&lista, -1, 100, 10, 10) == SKY_ERR_PARAMETRI);
	VERIFICA(CittaRandom(&lista, 10, 0, 10, 10) == SKY_ERR_PARAMETRI);
	VERIFICA(CittaRandom(&lista, 10, MAX + 1, 10, 10) == SKY_ERR_PARAMETRI);
	VERIFICA(CittaRandom(&lista, 10, 100, ALTEZZA_MAX + 1, 10) == SKY_ERR_PARAMETRI);
	VERIFICA(CittaRandom(NULL, 10, 100, 10, 10) == SKY_ERR_PARAMETRI);
	VERIFICA(lista == NULL);
	VERIFICA(CittaRandom(&lista, 0, 100, 10, 10) == SKY_OK && lista == NULL);

	srand(12345);
	for (giro = 0; giro < 60; ++giro) {
		static const int dimensioni[] = { 1, 2, 7, 100, 639, 640, 5000, MAX };
		int M = (giro % 5 == 0) ? 3000 : 1 + rand() % 200;
		int H = (giro % 7 == 0) ? ALTEZZA_MAX : 1 + rand() % 500;
		int B;

		n = dimensioni[giro % 8];
		B = (giro % 3 == 0) ? n : 1 + rand() % n;
		VERIFICA(CittaRandom(&lista, M, n, H, B) == SKY_OK);
		VERIFICA(NumeroEdifici(lista) == M);
		dentro = 1;
		for (p = lista; p != NULL; p = p->prox)
			if (p->x < 0 || p->Dx < 1 || p->Dx > B || p->Dy < 1 || p->Dy > H || p->x + p->Dx > n
			    || (p->prox != NULL && p->prox->x < p->x))
				dentro = 0;
		VERIFICA(dentro);

		sky = Calcola(lista, n);
		ControllaSkyline(sky, lista, n);
		LiberaSkyline(&sky);
		LiberaEdifici(&lista);
	}
}

/* ------------------------------------------------------------------------ */
/* Memoria                                                                  */
/* ------------------------------------------------------------------------ */

#if CONTROLLO_HEAP

static long daFarFallire = 0;       /* 0 = nessuna; k = la k-esima allocazione */
static long allocazioni = 0;

/* Chiamata dalla libreria C a ogni malloc: ritornando 0 la fa fallire. */
static int Intercetta(int tipo, void* dati, size_t dimensione, int tipoBlocco,
                      long richiesta, const unsigned char* file, int riga)
{
	(void)dati; (void)dimensione; (void)richiesta; (void)file; (void)riga;
	if (tipoBlocco == _CRT_BLOCK || tipo != _HOOK_ALLOC)
		return 1;
	++allocazioni;
	return !(daFarFallire != 0 && allocazioni == daFarFallire);
}

static long BlocchiAllocati(void)
{
	_CrtMemState stato;

	_CrtMemCheckpoint(&stato);
	return (long)stato.lCounts[_NORMAL_BLOCK];
}

/* Fa fallire a turno ogni allocazione di uno scenario completo e controlla
   che il programma segnali l'errore, non vada in crash e non perda memoria. */
static void TestMemoriaEsaurita(void)
{
	long totale = 0, k, prima = BlocchiAllocati();
	int  errori;

	/* la libreria C avvisa su stderr a ogni allocazione fatta fallire: */
	/* qui sono volute, quindi gli avvisi si spengono fino a fine test  */
	_CrtSetReportMode(_CRT_WARN, 0);
	_CrtSetAllocHook(Intercetta);
	for (k = 0; ; ++k) {
		PUNTEDIFICIO lista = NULL;
		PUNTSKYLINE  sky = NULL;
		int esito;

		allocazioni = 0;
		daFarFallire = k;           /* k == 0: giro senza errori, per contare */
		errori = 0;

		srand(7);
		esito = CittaRandom(&lista, 20, 200, 50, 30);
		if (esito != SKY_OK) {
			++errori;
			VERIFICA(esito == SKY_ERR_MEMORIA);
		}
		esito = InserimentoEdificio(&lista, 200, 5, 5, 5);
		if (esito != SKY_OK) {
			++errori;
			VERIFICA(esito == SKY_ERR_MEMORIA);
		}
		sky = Calcola(lista, 200);
		if (sky == NULL)
			++errori;               /* nessuna skyline a meta' */
		else
			ControllaSkyline(sky, lista, 200);
		VERIFICA(LunghezzaSkyline(sky, 200) >= 0);

		if (k == 0)
			totale = allocazioni;   /* allocazioni dello scenario completo */
		daFarFallire = 0;
		LiberaSkyline(&sky);
		LiberaEdifici(&lista);
		VERIFICA(errori == (k == 0 ? 0 : 1));
		VERIFICA(BlocchiAllocati() == prima);
		VERIFICA(_CrtCheckMemory());
		if (k > 0 && k >= totale)
			break;                  /* provate tutte le allocazioni */
	}
	_CrtSetAllocHook(NULL);
	_CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
	printf("  memoria esaurita simulata su ognuna delle %ld allocazioni\n", k);
	VERIFICA(k == totale && k > 30);
}

#endif /* CONTROLLO_HEAP */

int main(void)
{
#if CONTROLLO_HEAP
	long prima;

	/* controlla l'integrita' dell'heap a ogni allocazione e deallocazione */
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_ALWAYS_DF);
	_CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
	_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
	_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
	setvbuf(stdout, NULL, _IONBF, 0);
	prima = BlocchiAllocati();
#endif

	TestInserimento();
	TestEliminazione();
	TestSkyline();
	TestCittaRandom();

#if CONTROLLO_HEAP
	TestMemoriaEsaurita();
	VERIFICA(_CrtCheckMemory());                    /* heap integro           */
	VERIFICA(BlocchiAllocati() == prima);           /* nessun blocco perso    */
	if (BlocchiAllocati() != prima)
		_CrtDumpMemoryLeaks();
	printf("  controllo dell'heap di debug: attivo\n");
#else
	printf("  controllo dell'heap di debug: non disponibile in questa compilazione\n");
#endif

	printf("test_skyline: %d verifiche, %d fallite\n", eseguiti, falliti);
	return falliti == 0 ? 0 : 1;
}
