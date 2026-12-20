#include "stdafx.h"

#include "dll.h"
#include "XDinput.h"
#include "XDinput7.h"
#include "DeviceStatus.h"

///////////////////////////////////////////////////////////////////////

typedef HRESULT (WINAPI* dinputDirectInputCreateEx)(HINSTANCE hInst, DWORD dwVersion, REFIID riidGUID, LPVOID* ppvOut, LPUNKNOWN punkOuter);
static dinputDirectInputCreateEx directInputCreateEx = NULL;

typedef HRESULT (WINAPI* dinputDirectInputCreate)(HINSTANCE hInst, DWORD dwVersion, LPVOID* ppvOut, LPUNKNOWN punkOuter);
static dinputDirectInputCreate directInputCreate = NULL;

static HMODULE hDinputDll = NULL;
static LPVOID lpdi = NULL;
static LPVOID xdinput = NULL;
static DeviceStatus* hDevStat = NULL;
DWORD DinputVersion = 0;

///////////////////////////////////////////////////////////////////////

#ifdef _DEBUG
#include <crtdbg.h>
#include <fcntl.h>
#include <io.h>

void OpenConsole() {
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	AllocConsole();
	SetConsoleTitleW(L"XDinput Console");
	Sleep(500);

	LONG s = (LONG) GetStdHandle(STD_OUTPUT_HANDLE);
	INT h = _open_osfhandle(s, _O_TEXT);
	FILE* f = _fdopen(h, "w");
	*stdout = *f;
	setvbuf(stdout, NULL, _IONBF, 0);

	s = (LONG) GetStdHandle(STD_INPUT_HANDLE);
	h = _open_osfhandle(s, _O_TEXT);
	f = _fdopen(h, "r");
	*stdin = *f;
	setvbuf(stdin, NULL, _IONBF, 0);

	s = (LONG) GetStdHandle(STD_ERROR_HANDLE);
	h = _open_osfhandle(s, _O_TEXT);
	f = _fdopen(h, "w");
	*stderr = *f;
	setvbuf(stderr, NULL, _IONBF, 0);

	// Move console window beside Status window
	HWND hCon = FindWindow(NULL, L"XDinput Console");
	RECT rCon;
	int iConWidth, iConHeight;

	GetWindowRect(hCon, &rCon); // get console rect
	iConWidth = rCon.right - rCon.left;
	iConHeight = rCon.bottom - rCon.top;

	if(hDevStat) {
		RECT rd;
		GetWindowRect(hDevStat->hWindowHandle, &rd); // get status window rect
		MoveWindow(hCon, rd.right + 5, rd.top, iConWidth, iConHeight, TRUE);
	} else {
		MONITORINFO mi;
		POINT p;

		// Relocate to screen cursor is in
		GetCursorPos(&p);
		mi.cbSize = sizeof(MONITORINFO);
		HMONITOR hMon = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
		GetMonitorInfo(hMon, &mi);

		rCon.left = mi.rcWork.left + 10;
		rCon.top = mi.rcWork.top + 10;
		AdjustWindowRect(&rCon, GetWindowLong(hCon, GWL_STYLE), FALSE);

		MoveWindow(hCon, rCon.left, rCon.top, iConWidth, iConHeight, TRUE);
	}
}
#else
#define OpenConsole()  { /* DUMMY */ }
//#define puts(x)        { /* DUMMY */ }
//#define printf(x, ...) { /* DUMMY */ }
#endif

int LoadSystemDll(const WCHAR* dllName) {
	if(hDinputDll) return S_OK; // return OK since we already have it

	WCHAR dllPath[MAX_PATH];
	ZeroMemory(dllPath, MAX_PATH);

	// Find system directory
	GetSystemDirectoryW(dllPath, MAX_PATH);
	wcscat_s(dllPath, L"\\");
	wcscat_s(dllPath, dllName);

	logLine("Loading %s", dllPath);
	if(!(hDinputDll = LoadLibraryW(dllPath)))
		return E_FAIL;

	return S_OK;
}

///////////////////////////////////////////////////////////////////////

HRESULT WINAPI DirectInput8Create(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
HRESULT WINAPI DirectInputCreateA(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
HRESULT WINAPI DirectInputCreateW(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
HRESULT WINAPI DirectInputCreateEx(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);

///////////////////////////////////////////////////////////////////////

HRESULT WINAPI DirectInput8Create(HINSTANCE hInst, DWORD dwVersion, REFIID riidGUID, LPVOID* ppvOut, LPUNKNOWN punkOuter) {
#pragma C_EXPORT
	BOOL isAnsi = (riidGUID == IID_IDirectInput8A);
	DinputVersion = dwVersion;
	HRESULT hr = 0;

	logLine("Creating DirectInput8%c instance, version %d.%02d", isAnsi ? 'A' : 'W', (dwVersion & 0xFF00) >> 8, dwVersion & 255);

	// Check GUIDs
	if(riidGUID != IID_IDirectInput8A && riidGUID != IID_IDirectInput8W) {
		WCHAR strguid[40];
		printGUID(strguid, 40, riidGUID);
		logLine("[ERR] Application provided invalid GUID: %s", strguid);
		return DIERR_INVALIDPARAM;
	}

	// Check requested version
	if(dwVersion < 0x0800) {
		logLine("[ERR] Application requested old version: %d.%02d", (dwVersion & 0xFF00) >> 8, dwVersion & 255);
		return DIERR_OLDDIRECTINPUTVERSION;
	}

	// Load system DLL
	if(LoadSystemDll(L"DINPUT8.DLL"))
		return E_FAIL;

	if(!directInputCreateEx && !(directInputCreateEx = (dinputDirectInputCreateEx) GetProcAddress(hDinputDll, "DirectInput8Create")))
		return E_FAIL;

	// Create a base interface to work on when not referring to our wrapper
	if(!lpdi && FAILED(hr = directInputCreateEx(hInst, dwVersion, riidGUID, &lpdi, punkOuter)))
		return hr;

	xdinput = (*ppvOut = new XDinput(isAnsi, lpdi));
	return DI_OK;
}

HRESULT WINAPI DirectInputCreateA(HINSTANCE hInst, DWORD dwVersion, LPVOID* ppvOut, LPUNKNOWN pUnkOuter) {
#pragma C_EXPORT
	DinputVersion = dwVersion;
	HRESULT hr = 0;

	logLine("Creating DirectInputA instance, version %d.%02d", (dwVersion & 0xFF00) >> 8, dwVersion & 255);

	if(dwVersion > 0x0700) {
		logLine("[ERR] Application requested newer version from the wrong method: DirectInputCreateA %d.%02d", (dwVersion & 0xFF00) >> 8, dwVersion & 255);
		return DIERR_INVALIDPARAM;
	}

	// Load system DLL
	if(LoadSystemDll(L"DINPUT.DLL"))
		return E_FAIL;

	if(!directInputCreate && !(directInputCreate = (dinputDirectInputCreate) GetProcAddress(hDinputDll, "DirectInputCreateA")))
		return E_FAIL;

	// Create a base interface to work on when not referring to our wrapper
	if(!lpdi && FAILED(hr = directInputCreate(hInst, dwVersion, &lpdi, pUnkOuter)))
		return hr;

	xdinput = (*ppvOut = new XDinput7(TRUE, lpdi));
	return DI_OK;
}

HRESULT WINAPI DirectInputCreateW(HINSTANCE hInst, DWORD dwVersion, LPVOID* ppvOut, LPUNKNOWN pUnkOuter) {
#pragma C_EXPORT
	DinputVersion = dwVersion;
	HRESULT hr = 0;

	logLine("Creating DirectInputW instance, version: %d.%02d", (dwVersion & 0xFF00) >> 8, dwVersion & 255);

	if(dwVersion > 0x0700) {
		logLine("[ERR] Application requested newer version from the wrong method: DirectInputCreateW %d.%02d", (dwVersion & 0xFF00) >> 8, dwVersion & 255);
		return DIERR_INVALIDPARAM;
	}

	// Load system DLL
	if(LoadSystemDll(L"DINPUT.DLL"))
		return E_FAIL;

	if(!directInputCreate && !(directInputCreate = (dinputDirectInputCreate) GetProcAddress(hDinputDll, "DirectInputCreateW")))
		return E_FAIL;

	// Create a base interface to work on when not referring to our wrapper
	if(!lpdi && FAILED(hr = directInputCreate(hInst, dwVersion, &lpdi, pUnkOuter)))
		return hr;

	xdinput = (*ppvOut, new XDinput7(FALSE, lpdi));
	return DI_OK;
}

HRESULT WINAPI DirectInputCreateEx(HINSTANCE hInst, DWORD dwVersion, REFIID riidGUID, LPVOID* ppvOut, LPUNKNOWN pUnkOuter) {
#pragma C_EXPORT
	BOOL isAnsi = (riidGUID == IID_IDirectInput7A || riidGUID == IID_IDirectInput2A || riidGUID == IID_IDirectInputA);
	DinputVersion = dwVersion;
	HRESULT hr;

	logLine("Creating DirectInput%c instance, version %d.%02d", isAnsi ? 'A' : 'W', (dwVersion & 0xFF00) >> 8, dwVersion & 255);

	if(dwVersion > 0x0700) {
		logLine("[ERR] Application requested newer version from the wrong method: DirectInputCreateW %d.%02d", (dwVersion & 0xFF00) >> 8, dwVersion & 255);
		return DIERR_INVALIDPARAM;
	}

	// Load system DLL
	if(LoadSystemDll(L"DINPUT.DLL"))
		return E_FAIL;

	if(!directInputCreateEx && !(directInputCreateEx = (dinputDirectInputCreateEx) GetProcAddress(hDinputDll, "DirectInputCreateEx")))
		return E_FAIL;

	// Create a base interface to work on when not referring to our wrapper
	if(!lpdi && FAILED(hr = directInputCreateEx(hInst, dwVersion, riidGUID, &lpdi, pUnkOuter)))
		return hr;

	xdinput = (*ppvOut = new XDinput7(isAnsi, lpdi));
	return DI_OK;
}

STDAPI DllCanUnloadNow(void) {
#pragma comment(linker, "/EXPORT:DllCanUnloadNow@=DllCanUnloadNow,PRIVATE")

	if(xdinput && ((XDinput*) xdinput)->controllerCount > 0)
		return S_FALSE;

	return S_OK;
}

///////////////////////////////////////////////////////////////////////
void StartLogging() {
	OpenConsole();
	logOpen("xdinput.log");

	WCHAR currentPath[MAX_PATH];
	GetModuleFileName(NULL, currentPath, MAX_PATH);

	logLine("EXE Path: %s", currentPath);
}

void StopLogging() {
	logClose();
}

BOOL APIENTRY DllMain(HMODULE hInst, DWORD dwReason, LPVOID lpReserved) {
	switch(dwReason) {
		case DLL_PROCESS_ATTACH:
			hDevStat = new DeviceStatus(hInst);
			StartLogging();
			XInputEnable(TRUE);
			logLine("Attached to process");
			return TRUE;

		case DLL_PROCESS_DETACH: {
			XInputEnable(FALSE);

			if(lpdi)
				((LPUNKNOWN) lpdi)->Release();

			/*LPUNKNOWN xdiRef = (LPUNKNOWN) xdinput;
			if(xdiRef) { // && (int) *(int*) ((LPUNKNOWN) xdinput) > 0) {
				xdiRef->Release();
				//delete xdinput;
			}//*/

			if(hDinputDll)
				FreeLibrary(hDinputDll);

			if(hDevStat > 0)
				delete hDevStat;

			logLine("Detached from process");
			StopLogging();
			return TRUE;
		}

		case DLL_THREAD_ATTACH:
		case DLL_THREAD_DETACH:
			return TRUE;
	}

	return FALSE;
}
