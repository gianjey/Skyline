/*
 * main.c - Progetto Skyline Moroni GianLuca matricola 581148
 *
 * Programma a menu: costruisce una citta' di edifici, ne calcola la skyline
 * e la mostra come elenco di punti oppure in grafica stile Turbo C.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <io.h>
#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif
#include "skyline.h"
#include "tcgraph.h"
#include "vista.h"

#define MAX_EDIFICI    100000   /* edifici di una citta' casuale     */
#define MAX_ITERAZIONI 1000     /* iterazioni di un esperimento      */
#define ESC            27

/* Stato del programma */
static PUNTEDIFICIO punt_lista = NULL;      /* lista ordinata degli edifici   */
static PUNTSKYLINE  puntskyline = NULL;     /* skyline calcolata              */
static int  a[MAX + 1];                     /* ordinate della citta'          */
static int  n = MAX;                        /* diametro della citta'          */
static int  skylineAggiornata = 0;          /* 0 se la citta' e' cambiata     */
                                            /* dopo l'ultimo calcolo          */

/* ------------------------------------------------------------------------ */
/* Input da tastiera                                                        */
/* ------------------------------------------------------------------------ */

/* Chiude la grafica, dealloca skyline e lista edifici e termina. */
static void Termina(int codice)
{
	closegraph();
	LiberaSkyline(&puntskyline);
	LiberaEdifici(&punt_lista);
	exit(codice);
}

/* 1 se l'input arriva da una persona alla tastiera, 0 se arriva da un file
   o da un altro programma (per esempio dai test automatici). */
static int Interattivo(void)
{
	return _isatty(_fileno(stdin));
}

/* Legge una riga intera. Se l'input e' finito termina il programma. */
static void LeggiRiga(char* riga, size_t dimensione)
{
	int c;

	fflush(stdout);
	if (fgets(riga, (int)dimensione, stdin) == NULL) {
		printf("\n");
		Termina(EXIT_SUCCESS);
	}
	if (strchr(riga, '\n') == NULL)         /* riga piu' lunga del buffer: */
		while ((c = getchar()) != '\n' && c != EOF)     /* si scarta il resto */
			;
}

/* Legge fino a tre numeri interi separati da virgole o spazi.
   Ritorna quanti ne ha letti; -1 se nella riga c'e' altro. */
static int LeggiNumeri(const char* riga, long numeri[3])
{
	const char* p = riga;
	char* fine;
	int   quanti = 0;

	for (;;) {
		while (*p == ' ' || *p == '\t' || *p == ',' || *p == '\r' || *p == '\n')
			++p;
		if (*p == '\0')
			return quanti;
		if (quanti == 3)
			return -1;
		numeri[quanti] = strtol(p, &fine, 10);
		if (fine == p)
			return -1;
		++quanti;
		p = fine;
	}
}

/* Chiede un intero compreso tra minimo e massimo, finche' non e' valido. */
static int LeggiIntero(const char* richiesta, int minimo, int massimo)
{
	char riga[128];
	long numeri[3];
	int  quanti;

	for (;;) {
		printf("%s", richiesta);
		LeggiRiga(riga, sizeof riga);
		quanti = LeggiNumeri(riga, numeri);
		if (quanti == 0)
			continue;                       /* riga vuota: si richiede */
		if (quanti == 1 && numeri[0] >= minimo && numeri[0] <= massimo)
			return (int)numeri[0];
		printf("\nValore non valido: inserire un numero tra %d e %d", minimo, massimo);
	}
}

/* Chiede posizione, base e altezza di un edificio. */
static void LeggiEdificio(int* pos, int* bas, int* alt)
{
	char riga[128];
	long numeri[3];
	int  i, quanti, valido;

	for (;;) {
		printf("\nPosizione, base, altezza: ");
		LeggiRiga(riga, sizeof riga);
		quanti = LeggiNumeri(riga, numeri);
		if (quanti == 0)
			continue;
		valido = (quanti == 3);
		for (i = 0; valido && i < 3; ++i)   /* devono stare in un int */
			if (numeri[i] < -1000000 || numeri[i] > 1000000)
				valido = 0;
		if (valido) {
			*pos = (int)numeri[0];
			*bas = (int)numeri[1];
			*alt = (int)numeri[2];
			return;
		}
		printf("\nInserire tre numeri separati da virgole, per esempio 10,20,30");
	}
}

/* Attende un tasto. Alla tastiera basta premerlo (dalla console o dalla
   finestra grafica); se l'input arriva da un file ogni "tasto" e' una riga,
   di cui conta il primo carattere. */
static int LeggiTasto(void)
{
	char riga[128];

	fflush(stdout);
	if (Interattivo())
		return getch();
	LeggiRiga(riga, sizeof riga);
	return (riga[0] == '\n' || riga[0] == '\r') ? '\r' : (unsigned char)riga[0];
}

/* Chiede di scegliere uno dei tasti ammessi (minuscoli). Ritorna il tasto
   scelto, oppure ESC se l'utente rinuncia. */
static int LeggiScelta(const char* richiesta, const char* ammessi)
{
	int tasto;

	printf("%s", richiesta);
	for (;;) {
		tasto = LeggiTasto();
		if (tasto == ESC)
			return ESC;
		if (tasto == 0 || tasto == 0xE0) {  /* tasto speciale: si scarta */
			LeggiTasto();                   /* anche il suo codice       */
			continue;
		}
		tasto = tolower(tasto);
		if (tasto != '\0' && strchr(ammessi, tasto) != NULL) {
			printf("%c\n", tasto);
			return tasto;
		}
	}
}

static void Pausa(void)
{
	printf("\n\nPremi un tasto per continuare");
	LeggiTasto();
	printf("\n");
}

/* ------------------------------------------------------------------------ */
/* Operazioni sulla citta'                                                  */
/* ------------------------------------------------------------------------ */

/* Ad ogni nuova generazione di una citta' dealloca tutti i nodi della
   vecchia skyline e della lista edifici e azzera l'array con le ordinate. */
static void NuovaCitta(int dimensione)
{
	LiberaSkyline(&puntskyline);
	LiberaEdifici(&punt_lista);
	n = CostruisciCitta(dimensione, a);
	skylineAggiornata = 0;
}

/* Ad ogni ricalcolo dealloca la vecchia skyline, calcola le nuove ordinate
   e poi la nuova skyline. Ritorna 0 se la memoria e' esaurita. */
static int RicalcolaSkyline(void)
{
	LiberaSkyline(&puntskyline);
	CostruisciCitta(n, a);
	InserisciCoordinate(a, n, punt_lista);
	puntskyline = CalcolaSkyline(a, n);
	skylineAggiornata = (puntskyline != NULL);
	return puntskyline != NULL;
}

/* Controlla che la skyline sia stata calcolata; avvisa se e' vecchia. */
static int SkylinePronta(void)
{
	if (puntskyline == NULL) {
		printf("\nLa skyline non e' ancora stata calcolata: usare prima l'opzione 6");
		Pausa();
		return 0;
	}
	if (!skylineAggiornata)
		printf("\nAttenzione: la citta' e' cambiata dopo l'ultimo calcolo della skyline"
		       "\n(opzione 6 per ricalcolarla)\n");
	return 1;
}

/* Inizializza il modo grafico. Ritorna 0 se non e' possibile. */
static int ApriGrafica(void)
{
	/* Richiedi individuazione automatica dell'adattatore grafico */
	int gdriver = DETECT, gmode = 0, errorcode;

	setwindowtitle("Skyline - grafica stile Turbo C (VGA 640x480, 16 colori)");
	initgraph(&gdriver, &gmode, "");
	/* Controlla se ci sono errori */
	errorcode = graphresult();
	if (errorcode != grOk) { /* C'e' un errore */
		printf("\nErrore grafico: %s", grapherrormsg(errorcode));
		Pausa();
		return 0;
	}
	return 1;
}

/* Lascia il disegno sullo schermo finche' l'utente non preme un tasto. */
static void AttendiEChiudiGrafica(void)
{
	printf("\nDisegno nella finestra grafica: premi un tasto (nella finestra o qui)"
	       "\nper tornare al menu");
	LeggiTasto();
	/* Chiudi tutto */
	closegraph();
}

/* Visualizza gli edifici a video oppure come lista */

static void VisualizzaCitta(void)
{
	PUNTEDIFICIO puntedificio = punt_lista;
	VISTA vista;
	int   num = 1, modo;

	modo = LeggiScelta("\nVisualizzazione a Elenco o Grafica (e/g): ", "eg");
	if (modo == 'e')
	{
		clrscr();
		printf("\nElenco edifici presenti nella citta' di diametro %d:", n);
		printf("\n\n");
		if (puntedificio == NULL)
			printf("\nNessun edificio");
		while (puntedificio != NULL) {
			printf("\nEdificio%7d: ", num);
			printf("     Posizione:%7d", puntedificio->x);
			printf("     Base: %7d", puntedificio->Dx);
			printf("     Altezza: %7d", puntedificio->Dy);
			++num;
			puntedificio = puntedificio->prox;
		}
		Pausa();
	}
	else if (modo == 'g' && ApriGrafica())
	{
		vista = PreparaVista(n, AltezzaMassima(punt_lista));
		DisegnaIntestazione(&vista, "Citta'");
		DisegnaTerreno(&vista);
		DisegnaCitta(punt_lista, &vista);
		AttendiEChiudiGrafica();
	}
}

static void VisualizzaSkyline(void)
{
	PUNTSKYLINE vis = puntskyline;
	VISTA vista;
	long  altezza;
	int   modo, cittaSi;

	if (!SkylinePronta())
		return;
	modo = LeggiScelta("\nVisualizzazione a Punti o Grafica (p/g): ", "pg");
	if (modo == 'p') {
		printf("\nStampa della skyline");
		printf("\n\n");
		while (vis != NULL) {
			printf("%ld,%ld\t", vis->x, vis->y);
			vis = vis->prox;
		}
		Pausa();
	}
	else if (modo == 'g') {
		cittaSi = LeggiScelta("\nVuoi vedere anche la citta' sotto la skyline (s/n): ", "sn");
		if (cittaSi == ESC || !ApriGrafica())
			return;
		altezza = AltezzaMassimaSkyline(puntskyline);
		if (cittaSi == 's' && AltezzaMassima(punt_lista) > altezza)
			altezza = AltezzaMassima(punt_lista);
		vista = PreparaVista(n, altezza);
		DisegnaIntestazione(&vista, cittaSi == 's' ? "Citta' e skyline" : "Skyline");
		DisegnaTerreno(&vista);
		if (cittaSi == 's')
			DisegnaCitta(punt_lista, &vista);
		DisegnaSkyline(puntskyline, &vista);
		AttendiEChiudiGrafica();
	}
}

/* Chiede i parametri di una citta' casuale: numero di edifici, altezza e
   base massime. */
static void LeggiParametriRandom(int* M, int* H, int* B)
{
	char richiesta[96];

	*M = LeggiIntero("\nImmetti numero edifici: ", 0, MAX_EDIFICI);
	*H = LeggiIntero("\nImmetti altezza massima degli edifici: ", 1, ALTEZZA_MAX);
	sprintf(richiesta, "\nImmetti massima base degli edifici (base <= %d): ", n);
	*B = LeggiIntero(richiesta, 1, n);
}

static int LeggiDimensioneCitta(void)
{
	char richiesta[96];

	sprintf(richiesta, "\nImmetti la dimensione della citta' (max %d): ", MAX);
	return LeggiIntero(richiesta, 1, MAX);
}

static void Esperimento(void)
{
	int  i, k, M, H, B, esito = SKY_OK;
	long int lung;
	double r, s, t, TempTotRand = 0.0, TempTotCalc = 0.0, TotLung = 0.0;

	k = LeggiIntero("\nQuante iterazioni: ", 1, MAX_ITERAZIONI);
	NuovaCitta(LeggiDimensioneCitta());
	LeggiParametriRandom(&M, &H, &B);

	for (i = 0; i < k; ++i)
	{
		r = clock();
		NuovaCitta(n);              /* dealloca la citta' dell'iterazione precedente */
		printf("\n\nSto creando la citta'");
		esito = CittaRandom(&punt_lista, M, n, H, B);
		s = clock();
		if (esito != SKY_OK || !RicalcolaSkyline()) {
			esito = SKY_ERR_MEMORIA;
			break;
		}
		t = clock();
		printf("\n\nIterazione n %d", i + 1);
		printf("\nTempo per l'esecuzione di CittaRandom    %.3lf secondi", ((s - r) / CLOCKS_PER_SEC));
		printf("\nTempo per l'esecuzione di CalcolaSkyline %.3lf secondi", ((t - s) / CLOCKS_PER_SEC));
		lung = LunghezzaSkyline(puntskyline, n);
		printf("\nLa skyline e' lunga: %ld", lung);
		TempTotRand += ((s - r) / CLOCKS_PER_SEC);
		TempTotCalc += ((t - s) / CLOCKS_PER_SEC);
		TotLung += lung;
	}

	if (esito != SKY_OK) {
		printf("\n\nMemoria esaurita: esperimento interrotto");
		NuovaCitta(n);
		Pausa();
		return;
	}
	Pausa();
	clrscr();
	printf("\n\nRapporto finale");
	printf("\n\nLa media dei tempi di esecuzione per CittaRandom    e':%.3lf", (TempTotRand / k));
	printf("\nLa media dei tempi di esecuzione per CalcolaSkyline e':%.3lf", (TempTotCalc / k));
	printf("\nLa lunghezza media delle Skyline e'                   :%.0lf unita'", (TotLung / k));
	/* resta in memoria l'ultima citta' generata, con la sua skyline: */
	/* si puo' visualizzare con le opzioni 2 e 7                      */
	Pausa();
}

int main(void)
{
	int  scelta = -1, pos, bas, alt, M, H, B, esito;

#if defined(_MSC_VER) && defined(_DEBUG)
	/* Nelle compilazioni di debug la libreria C elenca su stderr, alla  */
	/* fine del programma, ogni blocco di memoria non deallocato         */
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	_CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
#endif

	srand((unsigned)time(NULL));    /* Inizializzazione rand */
	n = CostruisciCitta(n, a);
	while (scelta != 0) {
		clrscr();
		printf("\n");
		printf("\nPROGETTO SKYLINE");
		printf("\n\n\nMoroni Gianluca matricola 581148\n");
		printf("\n\nCitta' di diametro %d con %d edifici", n, NumeroEdifici(punt_lista));
		printf("\n\n 1. Costruisci Citta");
		printf("\n 2. Visualizza Citta");
		printf("\n 3. Inserisci Edificio");
		printf("\n 4. Elimina Edificio");
		printf("\n 5. Citta Random");
		printf("\n 6. Calcola skyline");
		printf("\n 7. Visualizza Skyline");
		printf("\n 8. Lunghezza Skyline");
		printf("\n 9. Esperimento");
		printf("\n 0. Per finire");
		scelta = LeggiIntero("\n\n Scegliere una opzione: ", 0, 9);

		switch (scelta) {
		case 1:
			clrscr();
			NuovaCitta(LeggiDimensioneCitta());
			break;
		case 2:
			clrscr();
			VisualizzaCitta();
			break;
		case 3:
			clrscr();
			printf("\nLa citta ha diametro %d l'edificio non viene inserito se le sue dimensioni", n);
			printf("\nsono incompatibili: (posizione + base) <= diametro citta,");
			printf("\nposizione >= 0, base >= 1, altezza tra 1 e %d\n", ALTEZZA_MAX);
			LeggiEdificio(&pos, &bas, &alt);
			esito = InserimentoEdificio(&punt_lista, n, pos, bas, alt);
			if (esito == SKY_OK)
				skylineAggiornata = 0;
			else {
				printf(esito == SKY_ERR_MEMORIA ? "\nMemoria esaurita: edificio non inserito"
				                                : "\nDimensioni incompatibili: edificio non inserito");
				Pausa();
			}
			break;
		case 4:
			clrscr();
			printf("\nInserisci l'informazione da eliminare: ");
			LeggiEdificio(&pos, &bas, &alt);
			if (EliminazioneEdificio(&punt_lista, pos, bas, alt))
				skylineAggiornata = 0;
			else {
				printf("\nEdificio non presente ");
				Pausa();
			}
			break;
		case 5:
			clrscr();
			NuovaCitta(LeggiDimensioneCitta());
			LeggiParametriRandom(&M, &H, &B);
			printf("\nSto creando la citta'");
			if (CittaRandom(&punt_lista, M, n, H, B) != SKY_OK) {
				printf("\nMemoria esaurita: la citta' contiene solo %d edifici", NumeroEdifici(punt_lista));
				Pausa();
			}
			break;
		case 6:
			clrscr();
			if (RicalcolaSkyline())
				printf("\nSkyline calcolata");
			else
				printf("\nMemoria esaurita: skyline non calcolata");
			Pausa();
			break;
		case 7:
			clrscr();
			VisualizzaSkyline();
			break;
		case 8:
			clrscr();
			if (SkylinePronta()) {
				printf("\nLa Skyline e' lunga: %ld  unita'", LunghezzaSkyline(puntskyline, n));
				Pausa();
			}
			break;
		case 9:
			clrscr();
			Esperimento();
			break;
		} /* end switch */
	} /* end while */

	/* dealloco tutti i nodi della skyline e della lista edifici */
	LiberaSkyline(&puntskyline);
	LiberaEdifici(&punt_lista);
	printf("\n");
	return 0;
} /* end main */
