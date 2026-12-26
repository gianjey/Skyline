/*
 * tcgraph.c - Grafica in stile Turbo C per Windows 10 e 11 (Win32 + GDI)
 *
 * Come funziona
 * -------------
 * - Lo schermo di Turbo C e' una bitmap in memoria (DIB a 32 bit) grande
 *   quanto il modo grafico scelto, per esempio 640x480. Tutte le funzioni di
 *   disegno scrivono li', mai direttamente sulla finestra.
 * - La finestra vive in un thread suo, con il suo ciclo dei messaggi: cosi'
 *   resta viva (si ridisegna, si sposta, si ridimensiona) anche mentre il
 *   programma e' fermo ad aspettare l'utente sulla console.
 * - Quando Windows chiede di ridisegnare la finestra (WM_PAINT) la bitmap
 *   viene copiata ingrandita di un fattore intero, senza sfumare i pixel.
 * - Una sezione critica protegge la bitmap e la coda dei tasti, che sono
 *   usate da tutti e due i thread.
 * - closegraph chiude la finestra, aspetta la fine del thread e rilascia
 *   ogni risorsa: si puo' aprire e chiudere la grafica quante volte si vuole.
 */
#define TCGRAPH_NO_CONIO_NAMES
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tcgraph.h"

#define TCG_CLASSE   "TcGraphFinestra"
#define WM_TCG_CHIUDI (WM_APP + 1)
#define TCG_TASTI    64             /* capienza della coda dei tasti */

/* La tavolozza a 16 colori della EGA/VGA */
static const COLORREF tavolozza[16] = {
	RGB(  0,   0,   0), RGB(  0,   0, 170), RGB(  0, 170,   0), RGB(  0, 170, 170),
	RGB(170,   0,   0), RGB(170,   0, 170), RGB(170,  85,   0), RGB(170, 170, 170),
	RGB( 85,  85,  85), RGB( 85,  85, 255), RGB( 85, 255,  85), RGB( 85, 255, 255),
	RGB(255,  85,  85), RGB(255,  85, 255), RGB(255, 255,  85), RGB(255, 255, 255)
};

static struct {
	int      aperta;                /* 1 tra initgraph e closegraph         */
	int      esito;                 /* valore per graphresult               */
	int      larg, alt;             /* dimensioni dello schermo             */
	int      colore, sfondo, riemp; /* colori correnti                      */

	CRITICAL_SECTION cs;            /* protegge memdc e la coda dei tasti   */
	HDC      memdc;                 /* lo "schermo": DC in memoria          */
	HBITMAP  dib, bmpPrec;
	void*    bit;                   /* pixel della DIB (BGRA, dall'alto)    */
	HFONT    font, fontPrec;

	HANDLE   thread;                /* thread della finestra                */
	HANDLE   pronta;                /* evento: la finestra e' stata creata  */
	HANDLE   tasto;                 /* evento: c'e' un tasto in coda        */
	volatile HWND finestra;         /* NULL quando la finestra non c'e'     */
	volatile LONG chiusaUtente;

	int      coda[TCG_TASTI];       /* coda circolare dei tasti             */
	int      testa, quanti;
} g;

static char titolo[128] = "Grafica stile Turbo C";
static int  classeRegistrata = 0;

/* ------------------------------------------------------------------------ */
/* Coda dei tasti                                                           */
/* ------------------------------------------------------------------------ */

static void AccodaTasto(int tasto)
{
	EnterCriticalSection(&g.cs);
	if (g.quanti < TCG_TASTI) {
		g.coda[(g.testa + g.quanti) % TCG_TASTI] = tasto;
		++g.quanti;
	}
	LeaveCriticalSection(&g.cs);
	SetEvent(g.tasto);
}

static int EstraiTasto(int* tasto)
{
	int trovato = 0;

	EnterCriticalSection(&g.cs);
	if (g.quanti > 0) {
		*tasto = g.coda[g.testa];
		g.testa = (g.testa + 1) % TCG_TASTI;
		--g.quanti;
		trovato = 1;
	}
	if (g.quanti == 0)
		ResetEvent(g.tasto);
	LeaveCriticalSection(&g.cs);
	return trovato;
}

/* ------------------------------------------------------------------------ */
/* Finestra                                                                 */
/* ------------------------------------------------------------------------ */

/* Rettangolo della finestra in cui copiare lo schermo: il piu' grande che ci
   sta mantenendo le proporzioni. Se lo spazio basta, l'ingrandimento e' un
   numero intero, cosi' ogni pixel di Turbo C diventa un quadrato netto. */
static double RettangoloSchermo(HWND hwnd, RECT* dest)
{
	RECT   area;
	double scala, sy;
	int    larg, alt;

	GetClientRect(hwnd, &area);
	scala = (double)area.right / g.larg;
	sy = (double)area.bottom / g.alt;
	if (sy < scala)
		scala = sy;
	if (scala >= 1.0)
		scala = (double)(int)scala;
	larg = (int)(g.larg * scala);
	alt = (int)(g.alt * scala);
	if (larg < 1) larg = 1;
	if (alt < 1)  alt = 1;
	dest->left = (area.right - larg) / 2;
	dest->top = (area.bottom - alt) / 2;
	dest->right = dest->left + larg;
	dest->bottom = dest->top + alt;
	return scala;
}

static void Ridisegna(HWND hwnd)
{
	PAINTSTRUCT ps;
	RECT   area, dest, banda;
	HBRUSH nero = (HBRUSH)GetStockObject(BLACK_BRUSH);
	double scala;
	HDC    dc = BeginPaint(hwnd, &ps);

	GetClientRect(hwnd, &area);
	scala = RettangoloSchermo(hwnd, &dest);

	/* bande nere attorno allo schermo quando la finestra ha altre proporzioni */
	SetRect(&banda, 0, 0, area.right, dest.top);               FillRect(dc, &banda, nero);
	SetRect(&banda, 0, dest.bottom, area.right, area.bottom);  FillRect(dc, &banda, nero);
	SetRect(&banda, 0, dest.top, dest.left, dest.bottom);      FillRect(dc, &banda, nero);
	SetRect(&banda, dest.right, dest.top, area.right, dest.bottom); FillRect(dc, &banda, nero);

	EnterCriticalSection(&g.cs);
	SetStretchBltMode(dc, scala >= 1.0 ? COLORONCOLOR : HALFTONE);
	SetBrushOrgEx(dc, 0, 0, NULL);
	StretchBlt(dc, dest.left, dest.top, dest.right - dest.left, dest.bottom - dest.top,
	           g.memdc, 0, 0, g.larg, g.alt, SRCCOPY);
	LeaveCriticalSection(&g.cs);

	EndPaint(hwnd, &ps);
}

/* Tasti che non producono un carattere: come in Turbo C, getch ritorna
   prima 0 e poi il codice (scan code) del tasto. */
static int TastoSpeciale(WPARAM vk)
{
	if (vk >= VK_F1 && vk <= VK_F10)
		return 1;
	switch (vk) {
	case VK_LEFT: case VK_RIGHT: case VK_UP: case VK_DOWN:
	case VK_HOME: case VK_END: case VK_PRIOR: case VK_NEXT:
	case VK_INSERT: case VK_DELETE:
		return 1;
	}
	return 0;
}

static LRESULT CALLBACK ProceduraFinestra(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg) {
	case WM_PAINT:
		Ridisegna(hwnd);
		return 0;
	case WM_ERASEBKGND:             /* lo sfondo lo disegna Ridisegna:     */
		return 1;                   /* cosi' la finestra non sfarfalla     */
	case WM_SIZE:
		InvalidateRect(hwnd, NULL, FALSE);
		return 0;
	case WM_CHAR:
		AccodaTasto((int)(wp & 0xFF));
		return 0;
	case WM_KEYDOWN:
		if (TastoSpeciale(wp)) {
			AccodaTasto(0);
			AccodaTasto((int)((lp >> 16) & 0xFF));
			return 0;
		}
		break;
	case WM_CLOSE:                  /* l'utente ha chiuso la finestra:     */
		InterlockedExchange(&g.chiusaUtente, 1);   /* vale come un Esc     */
		DestroyWindow(hwnd);
		return 0;
	case WM_TCG_CHIUDI:             /* richiesta di closegraph             */
		DestroyWindow(hwnd);
		return 0;
	case WM_DESTROY:
		g.finestra = NULL;
		if (g.chiusaUtente)
			AccodaTasto(27);
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcA(hwnd, msg, wp, lp);
}

/* Chiede a Windows di non ingrandire lui la finestra sui monitor ad alta
   densita' (lo farebbe sfumando i pixel): ci pensa RettangoloSchermo. La
   funzione esiste da Windows 10 1607, quindi la si cerca a tempo di
   esecuzione; se manca non succede nulla. Vale solo per questo thread. */
static void ImpostaDpi(void)
{
	typedef HANDLE (WINAPI* FUNZ)(HANDLE);
	HMODULE user32 = GetModuleHandleA("user32.dll");
	FUNZ    imposta;

	if (user32 == NULL)
		return;
	imposta = (FUNZ)(void*)GetProcAddress(user32, "SetThreadDpiAwarenessContext");
	if (imposta != NULL) {
		if (imposta((HANDLE)(LONG_PTR)-4) == NULL)  /* per monitor, versione 2 */
			imposta((HANDLE)(LONG_PTR)-3);          /* per monitor             */
	}
}

/* Barra del titolo scura (Windows 11 e Windows 10 dalla versione 2004). */
static void TitoloScuro(HWND hwnd)
{
	typedef HRESULT (WINAPI* FUNZ)(HWND, DWORD, LPCVOID, DWORD);
	HMODULE dwm = LoadLibraryA("dwmapi.dll");
	FUNZ    imposta;
	BOOL    scuro = TRUE;

	if (dwm == NULL)
		return;
	imposta = (FUNZ)(void*)GetProcAddress(dwm, "DwmSetWindowAttribute");
	if (imposta != NULL)
		imposta(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &scuro, sizeof scuro);
	FreeLibrary(dwm);
}

static HWND CreaFinestra(void)
{
	const DWORD stile = WS_OVERLAPPEDWINDOW;
	HINSTANCE   istanza = GetModuleHandleA(NULL);
	RECT        lavoro, r, cliente;
	int         fattore, fy, larg, alt;
	HWND        hwnd;

	if (!classeRegistrata) {
		WNDCLASSEXA wc;
		memset(&wc, 0, sizeof wc);
		wc.cbSize = sizeof wc;
		wc.style = CS_HREDRAW | CS_VREDRAW;
		wc.lpfnWndProc = ProceduraFinestra;
		wc.hInstance = istanza;
		wc.hIcon = LoadIconA(NULL, (LPCSTR)IDI_APPLICATION);
		wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
		wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
		wc.lpszClassName = TCG_CLASSE;
		if (!RegisterClassExA(&wc))
			return NULL;
		classeRegistrata = 1;
	}

	/* ingrandimento intero piu' grande che sta comodo sullo schermo */
	if (!SystemParametersInfoA(SPI_GETWORKAREA, 0, &lavoro, 0))
		SetRect(&lavoro, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
	fattore = (int)((lavoro.right - lavoro.left) * 0.95 / g.larg);
	fy = (int)((lavoro.bottom - lavoro.top) * 0.95 / g.alt);
	if (fy < fattore) fattore = fy;
	if (fattore < 1)  fattore = 1;

	SetRect(&r, 0, 0, g.larg * fattore, g.alt * fattore);
	AdjustWindowRectEx(&r, stile, FALSE, 0);
	larg = r.right - r.left;
	alt = r.bottom - r.top;
	hwnd = CreateWindowExA(0, TCG_CLASSE, titolo, stile,
	                       lavoro.left + ((lavoro.right - lavoro.left) - larg) / 2,
	                       lavoro.top + ((lavoro.bottom - lavoro.top) - alt) / 2,
	                       larg, alt, NULL, NULL, istanza, NULL);
	if (hwnd == NULL)
		return NULL;

	/* il bordo dipende dalla versione di Windows e dai DPI: si misura l'area
	   utile ottenuta e si corregge, cosi' e' esattamente quella voluta */
	if (GetClientRect(hwnd, &cliente)
	    && (cliente.right != g.larg * fattore || cliente.bottom != g.alt * fattore))
		SetWindowPos(hwnd, NULL, 0, 0,
		             larg + (g.larg * fattore - cliente.right),
		             alt + (g.alt * fattore - cliente.bottom),
		             SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	TitoloScuro(hwnd);
	return hwnd;
}

static DWORD WINAPI ThreadFinestra(LPVOID nonUsato)
{
	MSG  msg;
	HWND hwnd;

	(void)nonUsato;
	ImpostaDpi();
	hwnd = CreaFinestra();
	g.finestra = hwnd;
	if (hwnd != NULL) {
		/* Alla prima ShowWindow di un processo Windows ignora il parametro e
		   usa lo stato con cui il programma e' stato avviato (per esempio
		   "ridotto a icona" da un collegamento): la seconda chiamata rende
		   la finestra visibile in ogni caso. */
		ShowWindow(hwnd, SW_SHOWNORMAL);
		ShowWindow(hwnd, SW_SHOWNORMAL);
		SetForegroundWindow(hwnd);
		UpdateWindow(hwnd);
	}
	SetEvent(g.pronta);             /* initgraph puo' proseguire */
	if (hwnd == NULL)
		return 1;

	while (GetMessageA(&msg, NULL, 0, 0) > 0) {
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}
	return 0;
}

/* ------------------------------------------------------------------------ */
/* Apertura e chiusura                                                      */
/* ------------------------------------------------------------------------ */

/* Rilascia tutto quello che initgraph ha creato. La finestra deve essere
   gia' stata chiusa e il suo thread terminato. */
static void RilasciaRisorse(void)
{
	if (g.thread != NULL) CloseHandle(g.thread);
	if (g.pronta != NULL) CloseHandle(g.pronta);
	if (g.tasto != NULL)  CloseHandle(g.tasto);
	if (g.memdc != NULL) {
		if (g.fontPrec != NULL) SelectObject(g.memdc, g.fontPrec);
		if (g.bmpPrec != NULL)  SelectObject(g.memdc, g.bmpPrec);
		DeleteDC(g.memdc);
	}
	if (g.font != NULL) DeleteObject(g.font);
	if (g.dib != NULL)  DeleteObject(g.dib);
	DeleteCriticalSection(&g.cs);
	memset(&g, 0, sizeof g);
}

void initgraph(int* graphdriver, int* graphmode, const char* pathtodriver)
{
	BITMAPINFO bmi;
	int driver, modo, alt;

	(void)pathtodriver;             /* nessun driver da caricare */

	if (g.aperta)
		closegraph();

	driver = (graphdriver != NULL) ? *graphdriver : DETECT;
	modo = (graphmode != NULL) ? *graphmode : VGAHI;
	if (driver == DETECT) {
		driver = VGA;
		modo = VGAHI;
	}
	if (driver != VGA) {
		g.esito = grInvalidMode;
		return;
	}
	switch (modo) {
	case VGALO:  alt = 200; break;
	case VGAMED: alt = 350; break;
	case VGAHI:  alt = 480; break;
	default:
		g.esito = grInvalidMode;
		return;
	}

	memset(&g, 0, sizeof g);
	InitializeCriticalSection(&g.cs);
	g.larg = 640;
	g.alt = alt;
	g.colore = WHITE;
	g.sfondo = BLACK;
	g.riemp = WHITE;

	/* lo schermo: bitmap a 32 bit con la prima riga in alto */
	memset(&bmi, 0, sizeof bmi);
	bmi.bmiHeader.biSize = sizeof bmi.bmiHeader;
	bmi.bmiHeader.biWidth = g.larg;
	bmi.bmiHeader.biHeight = -g.alt;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	g.memdc = CreateCompatibleDC(NULL);
	if (g.memdc != NULL)
		g.dib = CreateDIBSection(g.memdc, &bmi, DIB_RGB_COLORS, &g.bit, NULL, 0);
	g.pronta = CreateEventA(NULL, TRUE, FALSE, NULL);
	g.tasto = CreateEventA(NULL, TRUE, FALSE, NULL);
	if (g.memdc == NULL || g.dib == NULL || g.pronta == NULL || g.tasto == NULL) {
		RilasciaRisorse();
		g.esito = grNoLoadMem;
		return;
	}
	g.bmpPrec = (HBITMAP)SelectObject(g.memdc, g.dib);
	memset(g.bit, 0, (size_t)g.larg * g.alt * 4);      /* schermo nero */

	/* carattere a punti fissi 8x12, senza sfumature, come in modo testo */
	g.font = CreateFontA(12, 8, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, OEM_CHARSET,
	                     OUT_RASTER_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY,
	                     FIXED_PITCH | FF_MODERN, "Terminal");
	if (g.font != NULL)
		g.fontPrec = (HFONT)SelectObject(g.memdc, g.font);
	SetBkMode(g.memdc, TRANSPARENT);
	SetTextAlign(g.memdc, TA_LEFT | TA_TOP);
	SelectObject(g.memdc, GetStockObject(DC_PEN));
	SelectObject(g.memdc, GetStockObject(DC_BRUSH));

	g.thread = CreateThread(NULL, 0, ThreadFinestra, NULL, 0, NULL);
	if (g.thread == NULL) {
		RilasciaRisorse();
		g.esito = grNoLoadMem;
		return;
	}
	WaitForSingleObject(g.pronta, INFINITE);
	if (g.finestra == NULL) {       /* la finestra non si e' aperta */
		WaitForSingleObject(g.thread, INFINITE);
		RilasciaRisorse();
		g.esito = grNotDetected;
		return;
	}

	g.aperta = 1;
	g.esito = grOk;
	if (graphdriver != NULL) *graphdriver = driver;
	if (graphmode != NULL)   *graphmode = modo;
}

void closegraph(void)
{
	HWND hwnd;
	int  esito;

	if (!g.aperta)
		return;
	hwnd = g.finestra;
	if (hwnd != NULL)
		PostMessageA(hwnd, WM_TCG_CHIUDI, 0, 0);
	/* il thread termina quando la finestra viene distrutta, sia che la
	   chiuda closegraph sia che l'abbia gia' chiusa l'utente */
	WaitForSingleObject(g.thread, INFINITE);
	esito = g.esito;
	RilasciaRisorse();
	g.esito = esito;
}

int graphresult(void)
{
	int esito = g.esito;

	g.esito = grOk;
	return esito;
}

const char* grapherrormsg(int errorcode)
{
	switch (errorcode) {
	case grOk:          return "Nessun errore";
	case grNoInitGraph: return "Grafica non inizializzata (usare initgraph)";
	case grNotDetected: return "Impossibile aprire la finestra grafica";
	case grNoLoadMem:   return "Memoria insufficiente per la grafica";
	case grInvalidMode: return "Driver o modo grafico non supportato";
	default:            return "Errore grafico";
	}
}

/* ------------------------------------------------------------------------ */
/* Disegno                                                                  */
/* ------------------------------------------------------------------------ */

/* Ogni funzione di disegno comincia con Inizio e finisce con Fine: Inizio
   rifiuta la chiamata se la grafica non e' aperta, Fine chiede a Windows di
   aggiornare la finestra. */
static int Inizio(void)
{
	if (!g.aperta) {
		g.esito = grNoInitGraph;
		return 0;
	}
	EnterCriticalSection(&g.cs);
	return 1;
}

static void Fine(void)
{
	HWND hwnd;

	LeaveCriticalSection(&g.cs);
	hwnd = g.finestra;
	if (hwnd != NULL)
		InvalidateRect(hwnd, NULL, FALSE);
}

void cleardevice(void)
{
	RECT r;

	if (!Inizio()) return;
	SetRect(&r, 0, 0, g.larg, g.alt);
	SetDCBrushColor(g.memdc, tavolozza[g.sfondo]);
	FillRect(g.memdc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
	Fine();
}

void setcolor(int color)      { g.colore = color & 15; }
int  getcolor(void)           { return g.colore; }
void setbkcolor(int color)    { g.sfondo = color & 15; }
int  getbkcolor(void)         { return g.sfondo; }
int  getmaxx(void)            { return g.aperta ? g.larg - 1 : 0; }
int  getmaxy(void)            { return g.aperta ? g.alt - 1 : 0; }

void setfillstyle(int pattern, int color)
{
	g.riemp = (pattern == EMPTY_FILL) ? g.sfondo : (color & 15);
}

void putpixel(int x, int y, int color)
{
	if (!Inizio()) return;
	SetPixelV(g.memdc, x, y, tavolozza[color & 15]);
	Fine();
}

int getpixel(int x, int y)
{
	COLORREF c;
	int i, colore = 0;

	if (!g.aperta) {
		g.esito = grNoInitGraph;
		return 0;
	}
	EnterCriticalSection(&g.cs);
	c = GetPixel(g.memdc, x, y);    /* CLR_INVALID fuori dallo schermo */
	LeaveCriticalSection(&g.cs);
	for (i = 0; i < 16; ++i)
		if (tavolozza[i] == c)
			colore = i;
	return colore;
}

void line(int x1, int y1, int x2, int y2)
{
	if (!Inizio()) return;
	SetDCPenColor(g.memdc, tavolozza[g.colore]);
	MoveToEx(g.memdc, x1, y1, NULL);
	LineTo(g.memdc, x2, y2);
	/* Windows non disegna l'ultimo punto di una linea, Turbo C si' */
	SetPixelV(g.memdc, x2, y2, tavolozza[g.colore]);
	Fine();
}

void rectangle(int left, int top, int right, int bottom)
{
	POINT p[5];

	if (!Inizio()) return;
	p[0].x = left;  p[0].y = top;
	p[1].x = right; p[1].y = top;
	p[2].x = right; p[2].y = bottom;
	p[3].x = left;  p[3].y = bottom;
	p[4] = p[0];
	SetDCPenColor(g.memdc, tavolozza[g.colore]);
	Polyline(g.memdc, p, 5);
	Fine();
}

void bar(int left, int top, int right, int bottom)
{
	RECT r;
	int  t;

	if (!Inizio()) return;
	if (left > right) { t = left; left = right; right = t; }
	if (top > bottom) { t = top; top = bottom; bottom = t; }
	SetRect(&r, left, top, right + 1, bottom + 1);  /* estremi compresi */
	SetDCBrushColor(g.memdc, tavolozza[g.riemp]);
	FillRect(g.memdc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
	Fine();
}

void outtextxy(int x, int y, const char* textstring)
{
	if (textstring == NULL) return;
	if (!Inizio()) return;
	SetTextColor(g.memdc, tavolozza[g.colore]);
	TextOutA(g.memdc, x, y, textstring, (int)strlen(textstring));
	Fine();
}

static SIZE MisuraTesto(const char* testo)
{
	SIZE s;

	s.cx = 0;
	s.cy = 0;
	if (testo == NULL)
		return s;
	if (!g.aperta) {
		g.esito = grNoInitGraph;
		return s;
	}
	EnterCriticalSection(&g.cs);
	GetTextExtentPoint32A(g.memdc, testo, (int)strlen(testo), &s);
	LeaveCriticalSection(&g.cs);
	return s;
}

int textwidth(const char* textstring)  { return (int)MisuraTesto(textstring).cx; }
int textheight(const char* textstring) { return (int)MisuraTesto(textstring).cy; }

/* ------------------------------------------------------------------------ */
/* Tastiera e console                                                       */
/* ------------------------------------------------------------------------ */

static int ConsoleInterattiva(void)
{
	return _isatty(_fileno(stdin));
}

int tc_kbhit(void)
{
	int quanti = 0;

	if (g.aperta) {
		EnterCriticalSection(&g.cs);
		quanti = g.quanti;
		LeaveCriticalSection(&g.cs);
	}
	if (quanti > 0)
		return 1;
	return ConsoleInterattiva() ? (_kbhit() != 0) : 0;
}

int tc_getch(void)
{
	int tasto;

	if (g.aperta) {
		for (;;) {
			if (EstraiTasto(&tasto))
				return tasto;
			if (ConsoleInterattiva()) {
				if (_kbhit())
					return _getch();
			}
			else if (g.finestra == NULL)
				break;              /* niente finestra e niente console */
			WaitForSingleObject(g.tasto, 30);
		}
	}
	return ConsoleInterattiva() ? _getch() : getchar();
}

void clrscr(void)
{
	HANDLE uscita = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_SCREEN_BUFFER_INFO info;
	COORD  inizio = { 0, 0 };
	DWORD  celle, scritte;

	fflush(stdout);
	if (!GetConsoleScreenBufferInfo(uscita, &info))
		return;                     /* l'uscita non e' una console */
	celle = (DWORD)info.dwSize.X * (DWORD)info.dwSize.Y;
	FillConsoleOutputCharacterA(uscita, ' ', celle, inizio, &scritte);
	FillConsoleOutputAttribute(uscita, info.wAttributes, celle, inizio, &scritte);
	SetConsoleCursorPosition(uscita, inizio);
}

void delay(unsigned milliseconds)
{
	Sleep(milliseconds);
}

/* ------------------------------------------------------------------------ */
/* Estensioni                                                               */
/* ------------------------------------------------------------------------ */

void setwindowtitle(const char* title)
{
	HWND hwnd;

	if (title == NULL)
		return;
	strncpy(titolo, title, sizeof titolo - 1);
	titolo[sizeof titolo - 1] = '\0';
	hwnd = g.aperta ? g.finestra : NULL;
	if (hwnd != NULL)
		SetWindowTextA(hwnd, titolo);
}

void* tc_window(void)
{
	return g.aperta ? (void*)g.finestra : NULL;
}

int tc_windowclosed(void)
{
	return g.aperta && g.chiusaUtente != 0;
}

/* Salva lo schermo in un file BMP a 24 bit. */
int tc_savebmp(const char* filename)
{
	BITMAPFILEHEADER fh;
	BITMAPINFOHEADER ih;
	const unsigned char* sorgente;
	unsigned char* riga;
	size_t lungRiga;
	FILE*  f;
	int    x, y, ok = 1;

	if (filename == NULL)
		return 0;
	if (!g.aperta) {
		g.esito = grNoInitGraph;
		return 0;
	}
	lungRiga = ((size_t)g.larg * 3 + 3) & ~(size_t)3;   /* righe multiple di 4 byte */
	riga = (unsigned char*)calloc(1, lungRiga);
	if (riga == NULL)
		return 0;
	f = fopen(filename, "wb");
	if (f == NULL) {
		free(riga);
		return 0;
	}

	memset(&fh, 0, sizeof fh);
	memset(&ih, 0, sizeof ih);
	fh.bfType = 0x4D42;             /* "BM" */
	fh.bfOffBits = sizeof fh + sizeof ih;
	fh.bfSize = (DWORD)(fh.bfOffBits + lungRiga * g.alt);
	ih.biSize = sizeof ih;
	ih.biWidth = g.larg;
	ih.biHeight = g.alt;            /* positivo: righe dal basso verso l'alto */
	ih.biPlanes = 1;
	ih.biBitCount = 24;
	ih.biCompression = BI_RGB;
	ok = fwrite(&fh, sizeof fh, 1, f) == 1 && fwrite(&ih, sizeof ih, 1, f) == 1;

	EnterCriticalSection(&g.cs);
	GdiFlush();                     /* GDI ha finito di scrivere nella bitmap */
	for (y = g.alt - 1; ok && y >= 0; --y) {
		sorgente = (const unsigned char*)g.bit + (size_t)y * g.larg * 4;
		for (x = 0; x < g.larg; ++x) {
			riga[x * 3 + 0] = sorgente[x * 4 + 0];
			riga[x * 3 + 1] = sorgente[x * 4 + 1];
			riga[x * 3 + 2] = sorgente[x * 4 + 2];
		}
		ok = fwrite(riga, 1, lungRiga, f) == lungRiga;
	}
	LeaveCriticalSection(&g.cs);

	if (fclose(f) != 0)
		ok = 0;
	free(riga);
	return ok;
}
