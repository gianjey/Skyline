/*
 * skyline.c - Progetto Skyline (Moroni Gianluca, matricola 581148)
 *
 * Lista ordinata degli edifici, calcolo della skyline e della sua lunghezza.
 */
#include <stdlib.h>
#include "skyline.h"

/* Inserimento del valore passato dall'utente nella lista degli edifici */
/* mantenendo l'ordinamento                                             */

int InserimentoEdificio(PUNTEDIFICIO* lista, int n, int pos, int bas, int alt)
{
	PUNTEDIFICIO p0, p1;

	/* Prima si controllano i parametri e solo dopo si alloca il nodo: cosi'  */
	/* un edificio rifiutato non lascia memoria allocata. Il confronto e'     */
	/* scritto come pos <= n - bas per non andare in overflow con pos + bas.  */
	if (lista == NULL || n < 1 || n > MAX)
		return SKY_ERR_PARAMETRI;
	if (pos < 0 || bas < 1 || alt < 1 || alt > ALTEZZA_MAX || bas > n || pos > n - bas)
		return SKY_ERR_PARAMETRI;

	/* Creazione nodoEdificio */

	p0 = (PUNTEDIFICIO)malloc(sizeof(NODOEDIFICIO));
	if (p0 == NULL)
		return SKY_ERR_MEMORIA;
	p0->x = pos;
	p0->Dx = bas;
	p0->Dy = alt;
	p0->prox = NULL;

	if (*lista == NULL || (*lista)->x > p0->x) { /* Lista vuota oppure valore */
		p0->prox = *lista;                       /* inferiore al primo: il    */
		*lista = p0;                             /* nodo diventa la testa     */
	}
	else {                                       /* Ricerca della posizione   */
		p1 = *lista;                             /* di inserimento            */
		while (p1->prox != NULL && p1->prox->x < p0->x)
			p1 = p1->prox;       /* scorre avanti p1                        */
		p0->prox = p1->prox;     /* connessione al nodoEdificio successivo  */
		p1->prox = p0;           /* connessione dal nodoEdificio precedente */
	}
	return SKY_OK;
}

/* Eliminazione dell'Edificio richiesto dalla lista ordinata degli edifici */

int EliminazioneEdificio(PUNTEDIFICIO* lista, int pos, int bas, int alt)
{
	PUNTEDIFICIO* punt;          /* punta al campo che punta al nodo in esame */
	PUNTEDIFICIO  daDeallocare;

	if (lista == NULL)
		return 0;

	/* La lista e' ordinata per posizione: ci si ferma appena la si supera */
	for (punt = lista; *punt != NULL && (*punt)->x <= pos; punt = &(*punt)->prox) {
		if ((*punt)->x == pos && (*punt)->Dx == bas && (*punt)->Dy == alt) {
			daDeallocare = *punt;
			*punt = daDeallocare->prox;  /* eliminazione nodoEdificio */
			free(daDeallocare);          /* libera la memoria         */
			return 1;
		}
	}
	return 0;
}

void LiberaEdifici(PUNTEDIFICIO* lista)
{
	PUNTEDIFICIO daDeallocare;

	if (lista == NULL)
		return;
	while (*lista != NULL) {
		daDeallocare = *lista;
		*lista = daDeallocare->prox;
		free(daDeallocare);
	}
}

void LiberaSkyline(PUNTSKYLINE* skyline)
{
	PUNTSKYLINE daDeallocare;

	if (skyline == NULL)
		return;
	while (*skyline != NULL) {
		daDeallocare = *skyline;
		*skyline = daDeallocare->prox;
		free(daDeallocare);
	}
}

int NumeroEdifici(PUNTEDIFICIO lista)
{
	int num = 0;

	for (; lista != NULL; lista = lista->prox)
		++num;
	return num;
}

int AltezzaMassima(PUNTEDIFICIO lista)
{
	int massima = 0;

	for (; lista != NULL; lista = lista->prox)
		if (lista->Dy > massima)
			massima = lista->Dy;
	return massima;
}

/* Costruisce una citta di dimensione n */

int CostruisciCitta(int n, int a[])
{
	int  ind;

	if (n < 1)   n = 1;          /* la dimensione non puo' uscire dall'array */
	if (n > MAX) n = MAX;        /* delle ordinate, che ha MAX + 1 elementi  */
	for (ind = 0; ind <= n; ind = ind + 1) a[ind] = 0;
	return n;
}

/* Inserisce le coordinate dell'edificio nell'array citta */
/* per la calcola skyline */

void InserisciCoordinate(int a[], int n, PUNTEDIFICIO p)
{
	int  x, fine;
	PUNTEDIFICIO punt = p;

	if (n < 1 || n > MAX)
		return;
	while (punt != NULL) {
		/* Gli indici vengono riportati in 0..n anche se la lista contiene */
		/* un edificio che non sta nella citta': mai scrivere fuori da a[] */
		fine = (punt->Dx > n - punt->x) ? n : punt->x + punt->Dx;
		for (x = (punt->x < 0) ? 0 : punt->x; x <= fine; ++x)
			if (a[x] < punt->Dy)
				a[x] = punt->Dy;
		punt = punt->prox;
	}
}

/* Inserisce un nuovo nodo della skyline in fondo ai precedenti.        */
/* Si tiene il puntatore alla coda, cosi' ogni inserimento costa O(1)   */
/* invece di riscorrere tutta la lista. Ritorna 0 se manca la memoria.  */

static int NuovoNodo(PUNTSKYLINE* testa, PUNTSKYLINE* coda, long int x, long int y)
{
	PUNTSKYLINE p0;

	/* Creazione elemento */

	p0 = (PUNTSKYLINE)malloc(sizeof(NODOSKYLINE));
	if (p0 == NULL)
		return 0;
	p0->x = x;
	p0->y = y;
	p0->prox = NULL;

	if (*testa == NULL)          /* Se la lista e' vuota, l'elemento diventa */
		*testa = p0;             /* il primo e unico della lista             */
	else
		(*coda)->prox = p0;      /* connessione dall'elemento precedente     */
	*coda = p0;
	return 1;
}

/* Calcola la skyline della citta */

PUNTSKYLINE CalcolaSkyline(const int a[], int n)
{
	int  x;                      /* indice array */
	int  ok;
	PUNTSKYLINE sky = NULL, coda = NULL;

	if (a == NULL || n < 1 || n > MAX)
		return NULL;

	ok = NuovoNodo(&sky, &coda, 0, 0);
	if (ok && a[0] != 0)
		ok = NuovoNodo(&sky, &coda, 0, a[0]);
	for (x = 1; ok && x <= n; ++x) {
		if (a[x - 1] < a[x]) { /* se l'ordinata precedente era < di quella attuale */
			ok = NuovoNodo(&sky, &coda, x, a[x - 1])
			  && NuovoNodo(&sky, &coda, x, a[x]);
		}
		else                   /* se l'ordinata precedente era > di quella attuale */
			if (a[x - 1] > a[x]) {
				ok = NuovoNodo(&sky, &coda, (x - 1), a[x - 1])
				  && NuovoNodo(&sky, &coda, (x - 1), a[x]);
			}
	}
	if (ok && a[n] != 0)                      /* se e' finita la citta con un */
		ok = NuovoNodo(&sky, &coda, n, a[n]); /* edificio sul bordo           */
	if (ok)
		ok = NuovoNodo(&sky, &coda, n, 0);

	if (!ok)                     /* memoria esaurita: non si lascia in giro */
		LiberaSkyline(&sky);     /* una skyline calcolata a meta'           */
	return sky;
}

/* Calcola la lunghezza della skyline */

long int LunghezzaSkyline(PUNTSKYLINE puntskyline, int n)
{
	long int  lung = 0;
	PUNTSKYLINE p = puntskyline;

	if (p == NULL)               /* skyline non ancora calcolata */
		return 0;

	while (p->prox != NULL) {
		if ((p->prox->x) == (p->x)) {                  /* se hanno la stessa ascissa */
			if ((p->prox->y) > (p->y))                 /* se l'ordinata successiva e' maggiore */
				lung = lung + ((p->prox->y) - (p->y)); /* calcola il segmento y successivo - y corrente */
			else                                       /* altrimenti */
				lung = lung + ((p->y) - (p->prox->y)); /* calcola il segmento y corrente - y successivo */
		}
		else {                                         /* analogo per le ordinate */
			if ((p->prox->y) == (p->y)) {
				if ((p->prox->x) > (p->x))
					lung = lung + ((p->prox->x) - (p->x));
				else
					lung = lung + ((p->x) - (p->prox->x));
			}
		}
		p = p->prox;
	}
	lung = lung + (n - (p->x)); /* perche' considero anche l'ultimo pezzo di terreno */
	return lung;
}

int CittaRandom(PUNTEDIFICIO* lista, int M, int n, int H, int B)
{
	int  i, x, y, z, esito;

	/* H e B sono usati come divisori: se fossero < 1 il programma */
	/* terminerebbe con una divisione per zero                     */
	if (lista == NULL || n < 1 || n > MAX || M < 0 || H < 1 || H > ALTEZZA_MAX || B < 1 || B > n)
		return SKY_ERR_PARAMETRI;

	for (i = 0; i < M; ++i)
	{
		x = ((rand() % B) + 1); /* genero la base tra 1 e B */
		y = ((rand() % H) + 1); /* genero l'altezza tra 1 e H */
		z = ((rand() % ((n + 1) - x))); /* genero la posizione considerando la */
		                                /* base e il diametro tra 0 e n        */
		esito = InserimentoEdificio(lista, n, z, x, y);
		if (esito != SKY_OK)
			return esito;
	}
	return SKY_OK;
}
