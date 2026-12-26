/*
 * vista.c - Disegno della citta' e della skyline sullo schermo grafico
 */
#include <stdio.h>
#include "tcgraph.h"
#include "vista.h"

VISTA PreparaVista(int n, long altezzaMax)
{
	VISTA vista;
	long  larghezza = getmaxx();                    /* 639 */
	long  altezza;

	if (n < 1)
		n = 1;
	vista.n = n;
	vista.base = getmaxy();                         /* 479: il terreno e' l'ultima riga */
	altezza = vista.base - VISTA_MARGINE_ALTO;

	vista.numX = 1; vista.denX = 1;                 /* scala 1:1 se la citta' ci sta */
	vista.numY = 1; vista.denY = 1;
	if (n > larghezza && larghezza > 0) {
		vista.numX = larghezza;
		vista.denX = n;
	}
	if (altezzaMax > altezza && altezza > 0) {
		vista.numY = altezza;
		vista.denY = altezzaMax;
	}
	return vista;
}

int VistaX(const VISTA* vista, long x)
{
	return (int)((long long)x * vista->numX / vista->denX);
}

int VistaY(const VISTA* vista, long y)
{
	return vista->base - (int)((long long)y * vista->numY / vista->denY);
}

void DisegnaIntestazione(const VISTA* vista, const char* titolo)
{
	static const char invito[] = "Premi un tasto per tornare al menu";
	char riga[96];

	setcolor(WHITE);
	outtextxy(4, 2, titolo);
	setcolor(LIGHTCYAN);
	outtextxy(getmaxx() - 4 - textwidth(invito), 2, invito);

	sprintf(riga, "Diametro %d  -  scala X 1:%.1f  Y 1:%.1f",
	        vista->n,
	        (double)vista->denX / vista->numX,
	        (double)vista->denY / vista->numY);
	setcolor(LIGHTGRAY);
	outtextxy(4, 16, riga);
}

void DisegnaTerreno(const VISTA* vista)
{
	setcolor(DARKGRAY);
	line(0, vista->base, VistaX(vista, vista->n), vista->base);     /* linea di terra */
}

/* Per ogni edificio si calcolano le coordinate e poi se ne tracciano i lati */

void DisegnaCitta(PUNTEDIFICIO edificio, const VISTA* vista)
{
	int sinistra, destra, tetto;

	setcolor(LIGHTGRAY);
	while (edificio != NULL) {
		sinistra = VistaX(vista, edificio->x);
		destra = VistaX(vista, (long)edificio->x + edificio->Dx);
		tetto = VistaY(vista, edificio->Dy);
		line(sinistra, vista->base, sinistra, tetto);
		line(sinistra, tetto, destra, tetto);
		line(destra, tetto, destra, vista->base);
		edificio = edificio->prox;
	}
}

/* Traccia i nodi della skyline invertendo l'asse y della modalita' grafica */

void DisegnaSkyline(PUNTSKYLINE skyline, const VISTA* vista)
{
	int x, y, xSucc, ySucc;

	if (skyline == NULL)            /* skyline non ancora calcolata */
		return;
	setcolor(YELLOW);
	x = VistaX(vista, skyline->x);
	y = VistaY(vista, skyline->y);
	while (skyline != NULL) {
		xSucc = VistaX(vista, skyline->x);
		ySucc = VistaY(vista, skyline->y);
		line(x, y, xSucc, ySucc);
		x = xSucc;
		y = ySucc;
		skyline = skyline->prox;
	}
}

long AltezzaMassimaSkyline(PUNTSKYLINE skyline)
{
	long massima = 0;

	for (; skyline != NULL; skyline = skyline->prox)
		if (skyline->y > massima)
			massima = skyline->y;
	return massima;
}
