#pragma once

class DeviceStatus {
	public:
		DeviceStatus(HINSTANCE);
		void CreateMainWindow(void);
		void DestroyMainWindow(void);
		HRESULT UpdateStatus(void);
		void DrawStatic(LPDRAWITEMSTRUCT);

		DWORD WINAPI ThreadProc(void);
		LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

		~DeviceStatus(void);

		HINSTANCE hInstance;
		HWND hWindowHandle;
		HANDLE hThreadHandle;
		UINT_PTR hTimerHandle;

	private:
		void DrawStickBox(HWND, HDC, int, int, int, int, int);
		void DrawTriggerBox(HWND, HDC, int, int, int, int, int);

		HWND pLT, pRT, tbLM, tbRM;
		HWND cbA, cbB, cbX, cbY, cbBack, cbStart, cbLB, cbRB, cbLT, cbRT, cbLS, cbRS;
		HWND cbDUP, cbDLT, cbDDN, cbDRT;
		HWND pText, pLStick, pRStick, pController, pBattery;

		// GDI handles
		HFONT hFont;
		HBRUSH hbrLightOn, hbrLightOff;
};
