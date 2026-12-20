#include "StdAfx.h"
#include "DeviceStatus.h"
#include <CommCtrl.h>
#include <XInput.h>
#include <WinGDI.h>

#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define WS_VISIBLECHILD (WS_VISIBLE | WS_CHILD)

const WCHAR DevStatClassName[] = L"XDinputDeviceStatus";
const WCHAR DevStatWindowTitle[] = L"XInput Status";

///////////////////////////////////////////////////////////////////////

LONG leftMotor[4] = {0};
LONG rightMotor[4] = {0};

int selectedPlayer = 0, lastSelectedPlayer = 4;
BYTE connectedPlayers = 0, lastConnectedPlayers = 255;
XINPUT_STATE status[4];
DWORD lastPacketNumber[4] = {-1};

float normalizedLX[4] = {0}, restingLX[4] = {0};
float normalizedLY[4] = {0}, restingLY[4] = {0};
float normalizedRX[4] = {0}, restingRX[4] = {0};
float normalizedRY[4] = {0}, restingRY[4] = {0};
float normalizedLT[4] = {0}, restingLT[4] = {0};
float normalizedRT[4] = {0}, restingRT[4] = {0};

///////////////////////////////////////////////////////////////////////

HRESULT DeviceStatus::UpdateStatus(void) {
	int index = selectedPlayer & 3;
	WCHAR label[25] = {0};
	XINPUT_STATE s;

	// Reset status flags
	connectedPlayers = 0;

	for(int i = 0; i < 4; i++) {
		ZeroMemory(&s, sizeof(XINPUT_STATE));

		if(XInputGetState(i, &s) == ERROR_SUCCESS)
			connectedPlayers |= (1 << i);

		status[i] = s;
	}

	// Update emblem if a controller has been [dis]connected or a selection changed
	if(lastSelectedPlayer != selectedPlayer || lastConnectedPlayers != connectedPlayers) {
		lastSelectedPlayer = selectedPlayer;
		lastConnectedPlayers = connectedPlayers;
		RedrawWindow(pController, NULL, NULL, RDW_INVALIDATE);

		// update the message too while we're at it
		if(connectedPlayers & (1 << index))
			swprintf_s(label, 25, L"#%d - Connected", index + 1);
		else
			swprintf_s(label, 25, L"#%d - Disconnected", index + 1);
		SetWindowTextW(pText, label);
	}

	// Update status preview
	s = status[index];
	if(lastPacketNumber[index] == s.dwPacketNumber)
		return 0; // return if there's nothing new

	lastPacketNumber[index] = s.dwPacketNumber;

	float fLX = SmoothingFunction(s.Gamepad.sThumbLX / 32768.0f, 0);
	float fLY = SmoothingFunction(s.Gamepad.sThumbLY / 32768.0f, 0);
	float fRX = SmoothingFunction(s.Gamepad.sThumbRX / 32768.0f, 0);
	float fRY = SmoothingFunction(s.Gamepad.sThumbRY / 32768.0f, 0);
	float fLT = SmoothingFunction(s.Gamepad.bLeftTrigger / 255.0f, 0);
	float fRT = SmoothingFunction(s.Gamepad.bRightTrigger / 255.0f, 0);

	if((s.Gamepad.wButtons & 0x0330) == 0x0330) { // LB+RB+Back+Start: Center
		restingLX[index] = fLX;
		restingLY[index] = fLY;
		restingRX[index] = fRX;
		restingRY[index] = fRY;
		restingLT[index] = fLT;
		restingRT[index] = fRT;
	}

	normalizedLX[index] = limitValue(-1, 1, fLX - restingLX[index]);
	normalizedLY[index] = limitValue(-1, 1, fLY - restingLY[index]);
	normalizedRX[index] = limitValue(-1, 1, fRX - restingRX[index]);
	normalizedRY[index] = limitValue(-1, 1, fRY - restingRY[index]);
	normalizedLT[index] = limitValue( 0, 1, fLT - restingLT[index]);
	normalizedRT[index] = limitValue( 0, 1, fRT - restingRT[index]);

	SendMessage(tbLM, TBM_SETPOS, TRUE, leftMotor[selectedPlayer & 3]);
	SendMessage(tbRM, TBM_SETPOS, TRUE, rightMotor[selectedPlayer & 3]);

	SendMessage(cbDUP,   BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbDLT,   BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbDDN,   BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbDRT,   BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbA,     BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_A ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbB,     BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_B ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbX,     BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_X ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbY,     BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_Y ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbBack,  BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_BACK ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbStart, BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_START ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbLB,    BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbRB,    BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbLS,    BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbRS,    BM_SETCHECK, (s.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbLT,    BM_SETCHECK, (s.Gamepad.bLeftTrigger >= 0xC0 ? BST_CHECKED : BST_UNCHECKED), 0);
	SendMessage(cbRT,    BM_SETCHECK, (s.Gamepad.bRightTrigger >= 0xC0 ? BST_CHECKED : BST_UNCHECKED), 0);

	RedrawWindow(pLT, NULL, NULL, RDW_INVALIDATE);
	RedrawWindow(pRT, NULL, NULL, RDW_INVALIDATE);
	RedrawWindow(pLStick, NULL, NULL, RDW_INVALIDATE);
	RedrawWindow(pRStick, NULL, NULL, RDW_INVALIDATE);
	RedrawWindow(pBattery, NULL, NULL, RDW_INVALIDATE);

	return 0;
}

///////////////////////////////////////////////////////////////////////

void DeviceStatus::DrawStickBox(HWND hwnd, HDC hdc, int index, int x, int y, int ww, int hh) {
	XINPUT_STATE s = status[index];
	int left = x;
	int top = y;

	// get box center
	x = x + (ww / 2);
	y = y + (hh / 2);

	// draw center +
	MoveToEx(hdc, x, y - 5, NULL);
	LineTo(hdc, x, y + 6);
	MoveToEx(hdc, x - 5, y, NULL);
	LineTo(hdc, x + 6, y);

	// get stick position depending on hwnd

	// do normalized axes
	if(hwnd == pLStick) {
		x = (int) (left + lerp(50, 100, normalizedLX[index]) + 1);
		y = (int) (top + lerp(50, 100, -normalizedLY[index]) + 1);
	} else {
		x = (int) (left + lerp(50, 100, normalizedRX[index]) + 1);
		y = (int) (top + lerp(50, 100, -normalizedRY[index]) + 1);
	}

	SelectObject(hdc, GetStockObject(NULL_PEN));
	SelectObject(hdc, GetStockObject(GRAY_BRUSH));
	Ellipse(hdc, x - 5, y - 5, x + 6, y + 6);

	// draw reported values
	if(hwnd == pLStick) {
		x = s.Gamepad.sThumbLX;
		y = -s.Gamepad.sThumbLY;
	} else {
		x = s.Gamepad.sThumbRX;
		y = -s.Gamepad.sThumbRY;
	}

	x = (int) (left + lerp(50, 100, x / 32768.0F) + 1);
	y = (int) (top + lerp(50, 100, y / 32768.0F) + 1);

	SelectObject(hdc, GetStockObject(BLACK_BRUSH));
	Ellipse(hdc, x - 5, y - 5, x + 6, y + 6);
}

void DeviceStatus::DrawTriggerBox(HWND hwnd, HDC hdc, int index, int x, int y, int ww, int hh) {
	XINPUT_STATE s = status[index];
	RECT r;

	r.top = y + 1;
	r.bottom = y + hh - 1;
	ww -= 2;

	if(hwnd == pLT) {
		r.right = x + ww + 1;
		x = (int) (x + lerp(0, ww, 1 - (s.Gamepad.bLeftTrigger / 255.0f)));
		r.left = (int) (x + lerp(0, ww, 1 - normalizedLT[index]));
	} else {
		r.left = x + 1;
		x = (int) (x + lerp(0, ww, s.Gamepad.bRightTrigger / 255.0f) + 1);
		r.right = (int) lerp(0, ww + 1, normalizedRT[index]);
	}

	// draw normalized value
	FillRect(hdc, &r, (HBRUSH) GetStockObject(LTGRAY_BRUSH));

	// draw reported value
	SelectObject(hdc, GetStockObject(BLACK_PEN));
	MoveToEx(hdc, x, r.top, NULL);
	LineTo(hdc, x, r.bottom);
}

void DeviceStatus::DrawStatic(LPDRAWITEMSTRUCT ds) {
	HWND hwnd = ds->hwndItem;
	HDC hdc = ds->hDC;
	int index = selectedPlayer & 3;
	int x = ds->rcItem.left, y = ds->rcItem.top;
	int ww = ds->rcItem.right - x;
	int hh = ds->rcItem.bottom - y;

	HGDIOBJ oldStroke = SelectObject(hdc, GetStockObject(DC_PEN));
	HGDIOBJ oldFill = SelectObject(hdc, GetStockObject(DC_BRUSH));

	if(hwnd == pController) {
		FillRect(hdc, &ds->rcItem, (HBRUSH) (COLOR_BTNFACE + 1));

		// Draw current controller's quadrant
		SelectObject(hdc, GetStockObject(BLACK_PEN));

		for(int i = 0; i < 4; i++) {
			if(connectedPlayers & (1 << i))
				SelectObject(hdc, i == selectedPlayer ? hbrLightOn : hbrLightOff);
			else
				SelectObject(hdc, GetStockObject(i == selectedPlayer ? GRAY_BRUSH : DKGRAY_BRUSH));

			if(i == 0) x = 90;
			if(i == 1) x = 0;
			if(i == 2) x = 180;
			if(i == 3) x = 270;

			BeginPath(hdc);
			MoveToEx(hdc, ds->rcItem.left + 25, ds->rcItem.top + 25, NULL);
			AngleArc(hdc, ds->rcItem.left + 25, ds->rcItem.top + 25, 24, (FLOAT) x, 90.0f);
			EndPath(hdc);
			StrokeAndFillPath(hdc);
		}

		// Draw XBOX "emblem"
		SelectObject(hdc, GetStockObject(BLACK_PEN));
		SelectObject(hdc, GetStockObject(GRAY_BRUSH));
		Ellipse(hdc, ds->rcItem.left + 4, ds->rcItem.top + 4, ds->rcItem.right - 4, ds->rcItem.bottom - 4);
	} else
	if(hwnd == pBattery) {
		RECT r;

		// clear background
		FillRect(hdc, &ds->rcItem, (HBRUSH) (COLOR_BTNFACE + 1));

		// ask the controller for its battery state
		XINPUT_BATTERY_INFORMATION batt;
		ZeroMemory(&batt, sizeof(XINPUT_BATTERY_INFORMATION));
		DWORD br = XInputGetBatteryInformation(index, BATTERY_DEVTYPE_GAMEPAD, &batt);

		if(br == ERROR_SUCCESS && batt.BatteryType > BATTERY_TYPE_WIRED) {
			// battery body
			r.left = ds->rcItem.left;
			r.top  = ds->rcItem.top;
			r.right = ds->rcItem.right - 1;
			r.bottom = ds->rcItem.bottom;
			FillRect(hdc, &r, (HBRUSH) GetStockObject(BLACK_BRUSH));

			// battery tip
			r.left = ds->rcItem.left + 27;
			r.top  = ds->rcItem.top + 6;
			r.right = ds->rcItem.right - 29;
			r.bottom = ds->rcItem.bottom + 14;
			FillRect(hdc, &r, (HBRUSH) GetStockObject(BLACK_BRUSH));

			// battery bars
			r.top = y + 4;
			r.bottom = y + 16;

			if(batt.BatteryLevel >= BATTERY_LEVEL_LOW) {
				r.left = x + 5;
				r.right = x + 10;
				FillRect(hdc, &r, (HBRUSH) GetStockObject(BLACK_BRUSH));
			}

			if(batt.BatteryLevel >= BATTERY_LEVEL_MEDIUM) {
				r.left = x + 12;
				r.right = x + 17;
				FillRect(hdc, &r, (HBRUSH) GetStockObject(BLACK_BRUSH));
			}

			if(batt.BatteryLevel >= BATTERY_LEVEL_FULL) {
				r.left = x + 19;
				r.right = x + 24;
				FillRect(hdc, &r, (HBRUSH) GetStockObject(BLACK_BRUSH));
			}
		}
	} else
	if(hwnd == pLT || hwnd == pRT || hwnd == pLStick || hwnd == pRStick) {
		FillRect(hdc, &ds->rcItem, (HBRUSH) (COLOR_WINDOW + 1));

		SelectObject(hdc, GetStockObject(BLACK_BRUSH));
		SelectObject(hdc, GetStockObject(BLACK_PEN));

		// draw stick or trigger
		if(hwnd == pLT || hwnd == pRT)
			DrawTriggerBox(hwnd, hdc, index, x, y, ww, hh);
		else
			DrawStickBox(hwnd, hdc, index, x, y, ww, hh);

		// draw border
		MoveToEx(hdc, x, y, NULL);
		SelectObject(hdc, GetStockObject(BLACK_BRUSH));
		SelectObject(hdc, GetStockObject(BLACK_PEN));
		LineTo(hdc, ds->rcItem.right - 1, ds->rcItem.top);
		LineTo(hdc, ds->rcItem.right - 1, ds->rcItem.bottom - 1);
		LineTo(hdc, ds->rcItem.left, ds->rcItem.bottom - 1);
		LineTo(hdc, ds->rcItem.left, ds->rcItem.top);
	}

	// Revert fill and stroke
	SelectObject(hdc, oldStroke);
	SelectObject(hdc, oldFill);
}

///////////////////////////////////////////////////////////////////////

DWORD WINAPI StaticThreadProc(LPVOID lpvParam) {
	return ((DeviceStatus*) lpvParam)->ThreadProc();
}

LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if(uMsg == WM_CREATE) {
		CREATESTRUCT* cs = (CREATESTRUCT*) lParam;
		SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG) cs->lpCreateParams);
		return 0;
	}

	return ((DeviceStatus*) GetWindowLongPtr(hwnd, GWLP_USERDATA))->WndProc(hwnd, uMsg, wParam, lParam);
}

///////////////////////////////////////////////////////////////////////

HWND CreateTrackbar(HWND hParent, HINSTANCE hInst, UINT xx, UINT yy, UINT ww, UINT hh, UINT iMin, UINT iMax) {
	HWND h = CreateWindowEx(
		0,
		TRACKBAR_CLASS,
		L"TrackbarClass",
		WS_VISIBLECHILD | TBS_NOTICKS | TBS_BOTH,
		xx, yy, ww, hh,
		hParent, NULL,
		hInst, NULL
	);

	SendMessage(h, TBM_SETRANGEMIN, FALSE, iMin);
	SendMessage(h, TBM_SETRANGEMAX, FALSE, iMax);
	SendMessage(h, TBM_SETPAGESIZE, FALSE, 1);
	SendMessage(h, TBM_SETPOS, TRUE, 0);

	return h;
}

HWND CreateToggleButton(HWND hParent, HINSTANCE hInst, UINT xx, UINT yy, UINT ww, UINT hh, LPCWSTR szText) {
	HWND h = CreateWindowEx(
		0,
		L"BUTTON",
		szText,
		WS_VISIBLECHILD | BS_CHECKBOX | BS_PUSHLIKE | BS_TEXT | BS_VCENTER | BS_CENTER,
		xx, yy, ww, hh,
		hParent, NULL,
		hInst, NULL
	);

	return h;
}

///////////////////////////////////////////////////////////////////////

DeviceStatus::DeviceStatus(HINSTANCE hInst) {
	hInstance = hInst;
	CreateMainWindow();
	hThreadHandle = CreateThread(NULL, 0, StaticThreadProc, this, 0, NULL);
}

void DeviceStatus::CreateMainWindow(void) {
	WNDCLASSEX w;
	ZeroMemory(&w, sizeof(WNDCLASSEX));
	ZeroMemory(&leftMotor, sizeof(LONG) * 4);
	ZeroMemory(&rightMotor, sizeof(LONG) * 4);

	w.cbSize = sizeof(WNDCLASSEX);
	w.lpszClassName = DevStatClassName;
	w.lpfnWndProc = StaticWndProc;
	w.hInstance = hInstance;
	w.hIcon = LoadIcon(hInstance, IDI_APPLICATION);
	w.hIconSm = LoadIcon(hInstance, IDI_APPLICATION);
	w.hCursor = LoadCursor(NULL, IDC_ARROW);
	w.hbrBackground = (HBRUSH) (COLOR_BTNFACE + 1);
	w.cbWndExtra = sizeof(DeviceStatus*);
	RegisterClassEx(&w);

	DWORD ws = WS_POPUP | WS_CAPTION;
	MONITORINFO mi;
	POINT p;
	RECT r;

	// Relocate to screen cursor is in
	GetCursorPos(&p);
	mi.cbSize = sizeof(MONITORINFO);
	HMONITOR hMon = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
	GetMonitorInfo(hMon, &mi);

	r.left = mi.rcWork.left + 10;
	r.top = mi.rcWork.top + 10;
	r.right = 404;
	r.bottom = 325;
	AdjustWindowRect(&r, ws, FALSE);

	hWindowHandle = CreateWindow(
		DevStatClassName,
		DevStatWindowTitle,
		ws,
		r.left, r.top + 10,
		r.right, r.bottom,
		NULL,
		NULL,
		hInstance,
		this
	);

	if(!hWindowHandle) {
		MessageBox(NULL, L"Failed to create status window", DevStatWindowTitle, MB_ICONERROR);
		return;
	}

	// Create font
	hFont = CreateFont(14, 0, 0, 0, FW_DONTCARE, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, VARIABLE_PITCH, TEXT("MS Shell Dlg"));

	// Create brushes
	hbrLightOn = CreateSolidBrush(RGB(35, 200, 34));
	hbrLightOff = CreateSolidBrush(RGB(23, 160, 22));

	// Create controls
	tbLM = CreateTrackbar(hWindowHandle, hInstance, 3, 276, 102, 15, 0, 65535);
	tbRM = CreateTrackbar(hWindowHandle, hInstance, 291, 276, 102, 15, 0, 65535);
	cbDUP = CreateToggleButton(hWindowHandle, hInstance, 111, 168, 30, 30, L"▲");
	cbDLT = CreateToggleButton(hWindowHandle, hInstance, 75, 204, 30, 30, L"◀");
	cbDDN = CreateToggleButton(hWindowHandle, hInstance, 111, 240, 30, 30, L"▼");
	cbDRT = CreateToggleButton(hWindowHandle, hInstance, 147, 204, 30, 30, L"▶");
	cbA = CreateToggleButton(hWindowHandle, hInstance, 327, 168, 30, 30, L"A");
	cbB = CreateToggleButton(hWindowHandle, hInstance, 363, 132, 30, 30, L"B");
	cbX = CreateToggleButton(hWindowHandle, hInstance, 291, 132, 30, 30, L"X");
	cbY = CreateToggleButton(hWindowHandle, hInstance, 327, 96, 30, 30, L"Y");
	cbBack = CreateToggleButton(hWindowHandle, hInstance, 111, 132, 66, 30, L"BACK");
	cbStart = CreateToggleButton(hWindowHandle, hInstance, 219, 132, 66, 30, L"START");
	cbLB = CreateToggleButton(hWindowHandle, hInstance, 3, 60, 102, 30, L"LB");
	cbRB = CreateToggleButton(hWindowHandle, hInstance, 291, 60, 102, 30, L"RB");
	cbLS = CreateToggleButton(hWindowHandle, hInstance, 111, 96, 30, 30, L"LS");
	cbRS = CreateToggleButton(hWindowHandle, hInstance, 291, 96, 30, 30, L"RS");
	cbLT = CreateToggleButton(hWindowHandle, hInstance, 3, 24, 102, 30, L"LT");
	cbRT = CreateToggleButton(hWindowHandle, hInstance, 291, 24, 102, 30, L"RT");

	pText = CreateWindowEx(0, L"STATIC", L"STATUS", WS_VISIBLECHILD | SS_CENTER,
		111, 3, 174, 15, hWindowHandle, NULL, hInstance, NULL);
	pLT = CreateWindowEx(0, L"STATIC", L"LTrigger", WS_VISIBLECHILD | SS_OWNERDRAW,
		3, 3, 102, 15, hWindowHandle, NULL, hInstance, NULL);
	pRT = CreateWindowEx(0, L"STATIC", L"RTrigger", WS_VISIBLECHILD | SS_OWNERDRAW,
		291, 3, 102, 15, hWindowHandle, NULL, hInstance, NULL);
	pLStick = CreateWindowEx(0, L"STATIC", L"LStick", WS_VISIBLECHILD | SS_OWNERDRAW,
		3, 96, 102, 102, hWindowHandle, NULL, hInstance, NULL);
	pRStick = CreateWindowEx(0, L"STATIC", L"RStick", WS_VISIBLECHILD | SS_OWNERDRAW,
		220, 168, 102, 102, hWindowHandle, NULL, hInstance, NULL);
	pBattery = CreateWindowEx(0, L"STATIC", L"BATTERY", WS_VISIBLECHILD | SS_OWNERDRAW,
		184, 96, 28, 20, hWindowHandle, NULL, hInstance, NULL);
	pController = CreateWindowEx(0, L"STATIC", L"XBOX", WS_VISIBLECHILD | SS_NOTIFY | SS_OWNERDRAW,
		173, 32, 51, 51, hWindowHandle, NULL, hInstance, NULL);

	// Apply font to relevant controls
	int controlCount = 21;
	HWND controls[] = {
		cbA, cbB, cbX, cbY, cbBack, cbStart, cbLB, cbRB, cbLT, cbRT, cbLS, cbRS,
		cbDUP, cbDLT, cbDDN, cbDRT, pText, pLStick, pRStick, pController, pBattery
	};

	for(int i = 0; i < controlCount; i++)
		SendMessage(controls[i], WM_SETFONT, (WPARAM) hFont, TRUE);

	ShowWindow(hWindowHandle, SW_NORMAL);
}

void DeviceStatus::DestroyMainWindow() {
	DestroyWindow(tbLM);
	DestroyWindow(tbRM);
	DestroyWindow(pLT);
	DestroyWindow(pRT);
	DestroyWindow(cbDUP);
	DestroyWindow(cbDLT);
	DestroyWindow(cbDDN);
	DestroyWindow(cbDRT);
	DestroyWindow(cbA);
	DestroyWindow(cbB);
	DestroyWindow(cbX);
	DestroyWindow(cbY);
	DestroyWindow(cbBack);
	DestroyWindow(cbStart);
	DestroyWindow(cbLB);
	DestroyWindow(cbRB);
	DestroyWindow(cbLT);
	DestroyWindow(cbRT);
	DestroyWindow(cbLS);
	DestroyWindow(cbRS);
	DestroyWindow(pText);
	DestroyWindow(pBattery);
	DestroyWindow(pLStick);
	DestroyWindow(pRStick);
	DestroyWindow(pController);

	DeleteObject(hFont);
	DeleteObject(hbrLightOn);
	DeleteObject(hbrLightOff);
}

DWORD WINAPI DeviceStatus::ThreadProc() {
	DWORD dwMsgResult;
	MSG m;

	ZeroMemory(&m, sizeof(MSG));
	hTimerHandle = SetTimer(hWindowHandle, (int) hWindowHandle, 1000 / 30, NULL);

	while((dwMsgResult = GetMessage(&m, hWindowHandle, 0, 0)) != 0) {
		if(dwMsgResult == -1) {
			LPWSTR errorMsg = NULL;
			dwMsgResult = GetLastError();
			logLine("ThreadProc 0x%08X error 0x%08X", hWindowHandle, dwMsgResult);
			FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
				NULL, dwMsgResult, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR) &errorMsg, 0, NULL);

			if(errorMsg) {
				logLine("  %s", errorMsg);
				LocalFree(errorMsg);
				errorMsg = NULL;
			}

			break;
		}

		TranslateMessage(&m);
		DispatchMessage(&m);
	}

	DestroyMainWindow();

	return 0;
}

LRESULT CALLBACK DeviceStatus::WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch(uMsg) {
		case WM_DESTROY:
			KillTimer(hWindowHandle, (int) hWindowHandle);
			PostQuitMessage(0);
			return 0;

		case WM_TIMER:
			if(wParam == (int) hWindowHandle)
				UpdateStatus();
			return 1;

		case WM_DRAWITEM:
			DrawStatic((LPDRAWITEMSTRUCT) lParam);
			return TRUE;

		case WM_COMMAND: {
			if(HIWORD(wParam) == STN_CLICKED) {
				POINT p;
				GetCursorPos(&p);
				ScreenToClient((HWND) lParam, &p);

				if(p.x < 25 && p.y < 25) selectedPlayer = 0;
				if(p.x > 25 && p.y < 25) selectedPlayer = 1;
				if(p.x < 25 && p.y > 25) selectedPlayer = 2;
				if(p.x > 25 && p.y > 25) selectedPlayer = 3;
				return 0;
			}
			break;
		}
	}

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

DeviceStatus::~DeviceStatus(void) {
	if(hWindowHandle)
		DestroyWindow(hWindowHandle);

	CloseHandle(hThreadHandle);
}
