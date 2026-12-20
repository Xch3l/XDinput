#include "StdAfx.h"
#include "XDinput7.h"

// Constructor
XDinput7::XDinput7(int isAnsi, LPVOID lpdi) {
	xdiBase = new XDinput(isAnsi, lpdi);
}

// Destructor
XDinput7::~XDinput7() {
	delete xdiBase;
}

///////////////////////////////////////////////////
/// IUnknown implements
ULONG WINAPI XDinput7::AddRef() {
	return xdiBase->AddRef();
}

HRESULT WINAPI XDinput7::QueryInterface(REFIID riid, LPVOID *ppvObject) {
	return xdiBase->QueryInterface(riid, ppvObject);
}

ULONG WINAPI XDinput7::Release() {
	return xdiBase->Release();
}

///////////////////////////////////////////////////
/// IDirectInput7 implements
HRESULT WINAPI XDinput7::CreateDevice(REFGUID rGuid, LPDIRECTINPUTDEVICE *lplpDirectInputDevice, LPUNKNOWN pUnkOuter) {
	return xdiBase->CreateDevice(rGuid, (LPDIRECTINPUTDEVICE8*) lplpDirectInputDevice, pUnkOuter);
}

HRESULT WINAPI XDinput7::EnumDevices(DWORD dwDevType, LPDIENUMDEVICESCALLBACK lpCallback, LPVOID pvRef, DWORD dwFlags) {
	return xdiBase->EnumDevices(dwDevType, lpCallback, pvRef, dwFlags);
}

HRESULT WINAPI XDinput7::FindDevice(REFGUID rGuidClass, LPCTSTR ptszName, LPGUID pGuidInstance) {
	return xdiBase->FindDevice(rGuidClass, ptszName, pGuidInstance);
}

HRESULT WINAPI XDinput7::GetDeviceStatus(REFGUID rGuidInstance) {
	return xdiBase->GetDeviceStatus(rGuidInstance);
}

HRESULT WINAPI XDinput7::Initialize(HINSTANCE hInst, DWORD dwVersion) {
	return xdiBase->Initialize(hInst, dwVersion);
}

HRESULT WINAPI XDinput7::RunControlPanel(HWND hwndOwner, DWORD dwFlags) {
	return xdiBase->RunControlPanel(hwndOwner, dwFlags);
}

HRESULT WINAPI XDinput7::CreateDeviceEx(REFGUID rGuid, REFIID riid, LPVOID *lplpObject, LPUNKNOWN pUnkOuter) {
	return xdiBase->CreateDevice(rGuid, (LPDIRECTINPUTDEVICE8*) lplpObject, pUnkOuter);
}
