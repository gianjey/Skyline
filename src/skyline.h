/*
 * skyline.h - Progetto Skyline (Moroni Gianluca, matricola 581148)
 *
 * Logica del progetto: lista ordinata degli edifici, calcolo della skyline
 * e della sua lunghezza. Questo modulo non fa input/output: e' usato sia dal
 * programma a menu (main.c) sia dai test (tests/).
 */
#ifndef SKYLINE_H
#define SKYLINE_H

#ifdef __cplusplus
extern "C" {
#endif

#define MAX 25000               /* diametro massimo della citta' */
#define ALTEZZA_MAX 30000       /* altezza massima di un edificio: con questo */
                                /* limite la lunghezza della skyline sta      */
                                /* sempre in un long int (32 bit su Windows)  */

/* Esito delle operazioni che possono fallire */
#define SKY_OK              0
#define SKY_ERR_PARAMETRI (-1)  /* dimensioni incompatibili con la citta' */
#define SKY_ERR_MEMORIA   (-2)  /* memoria esaurita                       */

struct nodoEdificio {
	int  x;                     /* posizione (ascissa del lato sinistro) */
	int  Dx;                    /* base                                  */
	int  Dy;                    /* altezza                               */
	struct nodoEdificio* prox;
};

struct nodoSkyline {
	long int  x;
	long int  y;
	struct nodoSkyline* prox;
};

typedef struct nodoEdificio  NODOEDIFICIO;
typedef struct nodoEdificio* PUNTEDIFICIO;
typedef struct nodoSkyline   NODOSKYLINE;
typedef struct nodoSkyline*  PUNTSKYLINE;

/* Inserisce un edificio nella lista mantenendola ordinata per posizione.
   L'edificio e' accettato solo se 1 <= n <= MAX, pos >= 0, bas >= 1,
   1 <= alt <= ALTEZZA_MAX e (pos + bas) <= n. Ritorna SKY_OK, SKY_ERR_PARAMETRI oppure
   SKY_ERR_MEMORIA; in caso di errore la lista non viene modificata. */
int InserimentoEdificio(PUNTEDIFICIO* lista, int n, int pos, int bas, int alt);

/* Elimina il primo edificio con posizione, base e altezza indicate.
   Ritorna 1 se l'edificio e' stato eliminato, 0 se non era presente. */
int EliminazioneEdificio(PUNTEDIFICIO* lista, int pos, int bas, int alt);

/* Deallocano tutti i nodi e azzerano il puntatore alla testa. */
void LiberaEdifici(PUNTEDIFICIO* lista);
void LiberaSkyline(PUNTSKYLINE* skyline);

/* Numero di edifici e altezza del piu' alto (0 se la lista e' vuota). */
int NumeroEdifici(PUNTEDIFICIO lista);
int AltezzaMassima(PUNTEDIFICIO lista);

/* Azzera le ordinate a[0..n]. Ritorna n riportato nell'intervallo 1..MAX. */
int CostruisciCitta(int n, int a[]);

/* Riporta in a[0..n] l'altezza massima degli edifici per ogni ascissa. */
void InserisciCoordinate(int a[], int n, PUNTEDIFICIO lista);

/* Calcola la skyline dalle ordinate a[0..n]. La lista ritornata va
   deallocata con LiberaSkyline. Ritorna NULL se n non e' valido o se la
   memoria e' esaurita (in tal caso non resta allocato nulla). */
PUNTSKYLINE CalcolaSkyline(const int a[], int n);

/* Lunghezza della skyline (0 se la skyline non e' stata calcolata). */
long int LunghezzaSkyline(PUNTSKYLINE skyline, int n);

/* Aggiunge M edifici casuali con base in 1..B e altezza in 1..H
   (1 <= B <= n, 1 <= H <= ALTEZZA_MAX).
   Ritorna SKY_OK, SKY_ERR_PARAMETRI (lista invariata) o SKY_ERR_MEMORIA
   (restano in lista gli edifici inseriti fino a quel momento). */
int CittaRandom(PUNTEDIFICIO* lista, int M, int n, int H, int B);

#ifdef __cplusplus
}
#endif

#endif /* SKYLINE_H */
