/*
 * vista.h - Disegno della citta' e della skyline sullo schermo grafico
 *
 * Le funzioni disegnano con le primitive in stile Turbo C di tcgraph.h e
 * vanno chiamate dopo initgraph.
 */
#ifndef VISTA_H
#define VISTA_H

#include "skyline.h"

#ifdef __cplusplus
extern "C" {
#endif

#define VISTA_MARGINE_ALTO 32   /* righe in alto riservate alle scritte */

/* Come le coordinate della citta' diventano pixel dello schermo.
   Un'ascissa x va nel pixel x * numX / denX; un'altezza y va nella riga
   base - y * numY / denY (l'asse y dello schermo punta verso il basso). */
typedef struct {
	int  n;                     /* diametro della citta'                  */
	int  base;                  /* riga dello schermo su cui sta il terreno */
	long numX, denX;            /* scala orizzontale (1/1 = un pixel per unita') */
	long numY, denY;            /* scala verticale                        */
} VISTA;

/* Prepara la vista per una citta' di diametro n con edifici alti al massimo
   altezzaMax. Se la citta' sta nello schermo la scala e' 1:1, come nel
   programma originale; altrimenti viene rimpicciolita quanto basta. */
VISTA PreparaVista(int n, long altezzaMax);

int  VistaX(const VISTA* vista, long x);    /* ascissa -> colonna dello schermo */
int  VistaY(const VISTA* vista, long y);    /* altezza -> riga dello schermo    */

void DisegnaIntestazione(const VISTA* vista, const char* titolo);
void DisegnaTerreno(const VISTA* vista);                      /* grigio scuro  */
void DisegnaCitta(PUNTEDIFICIO edificio, const VISTA* vista); /* grigio chiaro */
void DisegnaSkyline(PUNTSKYLINE skyline, const VISTA* vista); /* giallo        */

/* Ordinata piu' alta della skyline (0 se non e' stata calcolata). */
long AltezzaMassimaSkyline(PUNTSKYLINE skyline);

#ifdef __cplusplus
}
#endif

#endif /* VISTA_H */
