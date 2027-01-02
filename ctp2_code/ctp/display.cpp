#include "c3.h"

#include "display.h"

#include "pointerlist.h"
#include "appstrings.h"

#define COMPILE_MULTIMON_STUBS
#if defined(__AUI_USE_DIRECTX__)
#include <multimon.h>
#elif defined(__AUI_USE_SDL__)
#include <SDL2/SDL.h>
#endif

PointerList<CTPDisplayMode>	*g_displayModes = NULL;
#if defined(__AUI_USE_DIRECTX__)
PointerList<DisplayDevice>	*g_displayDevices = NULL;

DisplayDevice				g_displayDevice;

extern LPCWSTR				gszMainWindowClass;
extern LPCWSTR				gszMainWindowName;
extern HINSTANCE			gHInstance;
extern HWND					gHwnd;
extern LRESULT CALLBACK		WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam);
#endif
extern sint32				g_ScreenWidth;
extern sint32				g_ScreenHeight;
extern BOOL					g_exclusiveMode;
extern BOOL					g_createDirectDrawOnSecondary;

#include "profileDB.h"

#include <algorithm>               // std::min
extern ProfileDB			*g_theProfileDB;

#if defined(__AUI_USE_DIRECTX__)
BOOL CALLBACK display_FindDeviceCallbackEx(GUID* lpGUID, LPSTR szName,
								   LPSTR szDevice, LPVOID lParam, HMONITOR hMonitor)
{


	DisplayDevice *p = new DisplayDevice;

	if (lpGUID)
	{
		p->DisplayGUID = *lpGUID;
		p->szName = szName;
		p->lpGUID = &p->DisplayGUID;
		p->szDevice = szDevice;
	}
	else
	{
		p->lpGUID = NULL;
	}

	p->hMon = hMonitor;

	g_displayDevices->AddTail(p);

	return TRUE;
}

BOOL display_EnumerateDisplayDevices(void)
{
	HRESULT hres;
	HMODULE hModule;
	LPDIRECTDRAWENUMERATEEX pfnEnum;

	g_displayDevices = new PointerList<DisplayDevice>;

	memset(&g_displayDevice, 0, sizeof(DisplayDevice));

	hModule = GetModuleHandle("ddraw.dll");
	pfnEnum = (LPDIRECTDRAWENUMERATEEX)GetProcAddress(hModule, "DirectDrawEnumerateExA");

	if (pfnEnum != NULL)
	{


		hres = (*pfnEnum)(	display_FindDeviceCallbackEx,
							NULL,
							DDENUM_ATTACHEDSECONDARYDEVICES);
	}
	else
	{

		Assert(FALSE);
	}

	return TRUE;
}

HRESULT CALLBACK display_DisplayModeCallback(LPDDSURFACEDESC pdds, LPVOID lParam)
{
    sint32 width  = pdds->dwWidth;
    sint32 height = pdds->dwHeight;
    sint32 bpp    = pdds->ddpfPixelFormat.dwRGBBitCount;

	BOOL	legalSize = TRUE;

	if (width < 640 || height < 480)
		legalSize = FALSE;

	if (legalSize) {
		if (width < 1024 || height < 768) {
			if (
				!(width == 800 && height == 600))
				legalSize = FALSE;
		}
	}

	if (bpp == 16 && legalSize) {
		CTPDisplayMode *mode = new CTPDisplayMode;
		mode->width = width;
		mode->height = height;

		g_displayModes->AddTail(mode);
	}

	return S_FALSE;
}
#endif

void display_EnumerateDisplayModes(void)
{
#ifdef __AUI_USE_DIRECTX__
	HRESULT				hr;
	LPDIRECTDRAW		dd;

	hr = DirectDrawCreate(g_displayDevice.lpGUID, &dd, NULL);
	Assert(hr == DD_OK);
	if (hr != DD_OK) {
		c3errors_FatalDialog(appstrings_GetString(APPSTR_DIRECTX),
								appstrings_GetString(APPSTR_REINSTALLDIRECTX));
		return;
	}

	g_displayModes = new PointerList<CTPDisplayMode>;
#else
	g_displayModes = new PointerList<CTPDisplayMode>;

	static const int PRIMARY_DISPLAY = 0;
	int numberOfDisplayModes = SDL_GetNumDisplayModes(PRIMARY_DISPLAY);
	if (numberOfDisplayModes < 1) {
        c3errors_FatalDialog("CivApp", "Unable to find display-modes:\n%s\n", SDL_GetError());
        return;
    }

	SDL_DisplayMode displayMode;
	for (int i = 0; i < numberOfDisplayModes; i++) {
        const int rc = SDL_GetDisplayMode(PRIMARY_DISPLAY, i, &displayMode);
        if (rc < 0) {
            c3errors_FatalDialog("CivApp", "Unable to get display-mode:\n%s\n", SDL_GetError());
            return;
        }
        if (!display_IsLegalResolution(displayMode.w, displayMode.h) && (displayMode.h >= 600)) {
            CTPDisplayMode *mode = new CTPDisplayMode;
            if (!mode) {
                return;
            }
            mode->width = displayMode.w;
            mode->height = displayMode.h;
            g_displayModes->AddTail(mode);
        }
    }

	// The window is full-screen desktop and SDL scales the game's frame to it
	// (SDL_RenderSetLogicalSize), so any size works. Offer scaled-down sizes
	// with the desktop's aspect ratio: they enlarge map and interface alike
	// without the black bars a 4:3 mode leaves on a wide screen.
	SDL_DisplayMode desktop;
	if (SDL_GetDesktopDisplayMode(PRIMARY_DISPLAY, &desktop) == 0 && desktop.h > 768) {
		static const double scales[] = {1.25, 1.5, 1.75, 2.0, 2.5, 3.0};
		sint32 heights[sizeof(scales) / sizeof(scales[0]) + 1];
		size_t count = 0;
		for (size_t i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
			sint32 h = (sint32)(desktop.h / scales[i] + 0.5);
			if (h > 768)
				heights[count++] = h;
		}
		heights[count++] = 768; // The interface's smallest comfortable height

		for (size_t i = 0; i < count; i++) {
			sint32 h = heights[i];
			sint32 w = (sint32)((double)desktop.w * h / desktop.h) & ~7;
			if (!display_IsLegalResolution(w, h)) {
				CTPDisplayMode *mode = new CTPDisplayMode;
				mode->width = w;
				mode->height = h;
				g_displayModes->AddTail(mode);
			}
		}
	}
#endif

#ifdef __AUI_USE_DIRECTX__
	hr = dd->EnumDisplayModes(0, NULL, NULL, display_DisplayModeCallback);

	if (g_displayModes->GetCount() < 1) {
		c3errors_FatalDialog(appstrings_GetString(APPSTR_DIRECTX),
							appstrings_GetString(APPSTR_NO16BIT));

		return;
	}

	dd->Release();
#endif
}


BOOL display_IsLegalResolution(sint32 width, sint32 height)
{

	PointerList<CTPDisplayMode>::PointerListNode	*node;

	node = g_displayModes->GetHeadNode();
	while (node) {
		CTPDisplayMode *mode = node->GetObj();
		if (mode->width == width && mode->height == height) {

			return TRUE;
		}
		node = node->GetNext();
	}
	return FALSE;
}

#ifdef __AUI_USE_DIRECTX__
BOOL display_InitWindow( HINSTANCE hinst, int cmdshow )
{
	WNDCLASSW wc;

	gHInstance = hinst;

	wc.style = CS_DBLCLKS;
	wc.lpfnWndProc = WndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = hinst;
	wc.hIcon = LoadIcon(hinst, MAKEINTATOM(IDI_APPLICATION));
	wc.hCursor = NULL;
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszMenuName = NULL;
	wc.lpszClassName = gszMainWindowClass;

	if (!RegisterClassW(&wc)) return FALSE;

	DWORD	exStyle;

	if (g_exclusiveMode)
		exStyle = WS_EX_TOPMOST;
	else
		exStyle = WS_EX_APPWINDOW;




	HWND hwnd = FindWindowW(gszMainWindowClass, gszMainWindowName);
	if(hwnd) {

		if (IsIconic(hwnd)) {
			ShowWindow(hwnd, SW_RESTORE);
		}
		SetForegroundWindow (hwnd);

		exit(0);
	}

	gHwnd = CreateWindowExW(
		exStyle,
		gszMainWindowClass,
		gszMainWindowName,
		WS_POPUP | WS_VISIBLE,
		0,
		0,
		g_ScreenWidth,
		g_ScreenHeight,
		NULL,
		NULL,
		hinst,
		NULL);

	Assert(gHwnd != NULL);
	if (gHwnd == NULL) return FALSE;

    SetFocus(gHwnd);
	ShowWindow(gHwnd, cmdshow);
    UpdateWindow(gHwnd);

	return TRUE;
}
#endif

#ifndef __AUI_USE_DIRECTX__
// ctp2-redux: monitor pixels per game pixel, 0 when the picture is stretched
// (scaling off). With scaling the game runs at the size of the desktop
// divided by the factor (full screen) or the window is the resolution times
// the factor, and SDL enlarges the picture by whole pixels, so it stays sharp.
sint32 g_displayScale = 0;

static sint32 const k_SCALE_MAX        = 4;
static sint32 const k_SCALE_MIN_WIDTH  = 1024;
static sint32 const k_SCALE_MIN_HEIGHT = 768;

sint32 display_ScaleFor(sint32 wanted, bool windowed, sint32 & width, sint32 & height)
{
	if (wanted < 0) return 0;

	SDL_DisplayMode desktop;
	if (SDL_GetDesktopDisplayMode(0, &desktop) != 0) return 0;

	sint32 scale = std::min<sint32>(wanted, k_SCALE_MAX);
	if (windowed)
	{
		// the window: the chosen resolution, enlarged as far as it fits
		// (a bit of room for the title bar and the task bar)
		if (scale == 0)
		{
			scale = 1;
			while (scale < k_SCALE_MAX
			    && width  * (scale + 1) <= desktop.w
			    && height * (scale + 1) <= desktop.h * 9 / 10)
				++scale;
		}
	}
	else
	{
		// full screen: the desktop divided by the factor, at least 1024 x 768
		if (scale == 0)
		{
			scale = 1;
			while (scale < k_SCALE_MAX
			    && desktop.w / (scale + 1) >= k_SCALE_MIN_WIDTH
			    && desktop.h / (scale + 1) >= k_SCALE_MIN_HEIGHT)
				++scale;
		}
		width  = desktop.w / scale;
		height = desktop.h / scale;
	}

	return scale;
}

static void display_ApplyScale()
{
	sint32 width  = g_ScreenWidth;
	sint32 height = g_ScreenHeight;
	g_displayScale = display_ScaleFor(g_theProfileDB->GetDisplayScale(), g_theProfileDB->IsWindowedMode(), width, height);
	if (g_displayScale > 0)
	{
		g_ScreenWidth  = width;
		g_ScreenHeight = height;
	}
}
#endif

int display_Initialize(HINSTANCE hInstance, int iCmdShow)
{
#ifdef __AUI_USE_DIRECTX__
	display_EnumerateDisplayDevices();

	DisplayDevice	*device = g_displayDevices->GetTail();

	if (g_createDirectDrawOnSecondary && device != NULL) {

		g_displayDevice = *device;

		MONITORINFO	*monInfo = new MONITORINFO;

		monInfo->cbSize = sizeof(MONITORINFO);
		GetMonitorInfo(device->hMon, monInfo);

		g_ScreenWidth = monInfo->rcMonitor.right - monInfo->rcMonitor.left;
		g_ScreenHeight = monInfo->rcMonitor.bottom - monInfo->rcMonitor.top;

		g_displayDevice.rect = monInfo->rcMonitor;

		delete monInfo;
	} else {

		g_ScreenWidth = GetSystemMetrics(SM_CXSCREEN);
		g_ScreenHeight = GetSystemMetrics(SM_CYSCREEN);

		SetRect(&g_displayDevice.rect, 0, 0, g_ScreenWidth, g_ScreenHeight);
	}
#endif
	display_EnumerateDisplayModes();

	BOOL foundRes = FALSE;

	if (g_theProfileDB->IsTryWindowsResolution()) {
#ifdef __AUI_USE_SDL__
		SDL_DisplayMode desktop;
		if (SDL_GetDesktopDisplayMode(0, &desktop) == 0) {
			g_ScreenWidth  = desktop.w;
			g_ScreenHeight = desktop.h;
		}
#endif
		if (display_IsLegalResolution(g_ScreenWidth, g_ScreenHeight))
			foundRes = TRUE;
	}


	if (!foundRes) {
		if (display_IsLegalResolution(g_theProfileDB->GetScreenResWidth(),
									g_theProfileDB->GetScreenResHeight())) {
			g_ScreenWidth = g_theProfileDB->GetScreenResWidth();
			g_ScreenHeight = g_theProfileDB->GetScreenResHeight();
		} else {

			CTPDisplayMode *mode = g_displayModes->GetHead();

			if(mode) {
				g_ScreenWidth = mode->width;
				g_ScreenHeight = mode->height;
			} else {
				g_ScreenWidth = 800;
				g_ScreenHeight = 600;
			}
		}
	}


	if (g_createDirectDrawOnSecondary) {
		g_ScreenWidth = 800;
		g_ScreenHeight = 600;
	}

#ifndef __AUI_USE_DIRECTX__
	display_ApplyScale();
#endif

#ifdef __AUI_USE_DIRECTX__
	display_InitWindow(hInstance, iCmdShow);
#endif

	return 0;
}


void display_Cleanup()
{
#ifdef __AUI_USE_DIRECTX__
	if(g_displayDevices) {
		g_displayDevices->DeleteAll();
		delete g_displayDevices;
		g_displayDevices = NULL;
	}
#endif
	if(g_displayModes) {
		g_displayModes->DeleteAll();
		delete g_displayModes;
		g_displayModes = NULL;
	}
}
