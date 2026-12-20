#include "StdAfx.h"
#include "XDinputDevice7.h"

XDinputDevice7::XDinputDevice7(int index, BOOL isAnsi) {
	xdiBase = new XDinputDevice(index, isAnsi);
}

XDinputDevice7::~XDinputDevice7(void) {
	delete xdiBase;
}

///////////////////////////////////////////////////
/// IUnknown implements
ULONG WINAPI XDinputDevice7::AddRef() {
	return xdiBase->AddRef();
}

HRESULT WINAPI XDinputDevice7::QueryInterface(REFIID riid, LPVOID *ppvObject) {
	return xdiBase->QueryInterface(riid, ppvObject);
}

ULONG WINAPI XDinputDevice7::Release() {
	return xdiBase->Release();
}

///////////////////////////////////////////////////
/// IDirectInputDevice7 implements
HRESULT WINAPI XDinputDevice7::GetCapabilities(LPDIDEVCAPS lpDIDevCaps) {
	return xdiBase->GetCapabilities(lpDIDevCaps);
}

HRESULT WINAPI XDinputDevice7::EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKW lpCallback, LPVOID pvRef, DWORD dwFlags) {
	return xdiBase->EnumObjects(lpCallback, pvRef, dwFlags);
}

HRESULT WINAPI XDinputDevice7::GetProperty(REFGUID riid, LPDIPROPHEADER lpdiPropHeader) {
	return xdiBase->GetProperty(riid, lpdiPropHeader);
}

HRESULT WINAPI XDinputDevice7::SetProperty(REFGUID rGuidProp, LPCDIPROPHEADER pdiph) {
	return xdiBase->SetProperty(rGuidProp, pdiph);
}

HRESULT WINAPI XDinputDevice7::Acquire(void) {
	return xdiBase->Acquire();
}

HRESULT WINAPI XDinputDevice7::Unacquire(void) {
	return xdiBase->Unacquire();
}

HRESULT WINAPI XDinputDevice7::GetDeviceState(DWORD cbData, LPVOID lpvData) {
	return xdiBase->GetDeviceState(cbData, lpvData);
}

HRESULT WINAPI XDinputDevice7::GetDeviceData(DWORD a, LPDIDEVICEOBJECTDATA b, LPDWORD c, DWORD d) {
	return xdiBase->GetDeviceData(a, b, c, d);
}

HRESULT WINAPI XDinputDevice7::SetDataFormat(LPCDIDATAFORMAT lpFormat) {
	return xdiBase->SetDataFormat(lpFormat);
}

HRESULT WINAPI XDinputDevice7::SetEventNotification(HANDLE handle) {
	return xdiBase->SetEventNotification(handle);
}

HRESULT WINAPI XDinputDevice7::SetCooperativeLevel(HWND hWnd, DWORD dwFlags) {
	return xdiBase->SetCooperativeLevel(hWnd, dwFlags);
}

HRESULT WINAPI XDinputDevice7::GetObjectInfo(LPDIDEVICEOBJECTINSTANCEW lpdi, DWORD a, DWORD b) {
	return xdiBase->GetObjectInfo(lpdi, a, b);
}

HRESULT WINAPI XDinputDevice7::GetDeviceInfo(LPDIDEVICEINSTANCEW lpdi) {
	return xdiBase->GetDeviceInfo(lpdi);
}

HRESULT WINAPI XDinputDevice7::RunControlPanel(HWND hWnd, DWORD dwFlags) {
	return xdiBase->RunControlPanel(hWnd, dwFlags);
}

HRESULT WINAPI XDinputDevice7::Initialize(HINSTANCE hInstance, DWORD dwFlags, REFGUID riid) {
	return xdiBase->Initialize(hInstance, dwFlags, riid);
}

HRESULT WINAPI XDinputDevice7::CreateEffect(REFGUID rGuid, LPCDIEFFECT lpEff, LPDIRECTINPUTEFFECT *lpDeff, LPUNKNOWN pUnkOuter) {
	return xdiBase->CreateEffect(rGuid, lpEff, lpDeff, pUnkOuter);
}

HRESULT WINAPI XDinputDevice7::EnumEffects(LPDIENUMEFFECTSCALLBACKW lpCallback, LPVOID pvRef, DWORD dwEffType) {
	return xdiBase->EnumEffects(lpCallback, pvRef, dwEffType);
}

HRESULT WINAPI XDinputDevice7::GetEffectInfo(LPDIEFFECTINFOW pdei, REFGUID rGuid) {
	return xdiBase->GetEffectInfo(pdei, rGuid);
}

HRESULT WINAPI XDinputDevice7::GetForceFeedbackState(LPDWORD pdwOut) {
	return xdiBase->GetForceFeedbackState(pdwOut);
}

HRESULT WINAPI XDinputDevice7::SendForceFeedbackCommand(DWORD dwFlags) {
	return xdiBase->SendForceFeedbackCommand(dwFlags);
}

HRESULT WINAPI XDinputDevice7::EnumCreatedEffectObjects(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK lpCallback, LPVOID pvRef, DWORD dwF) {
	return xdiBase->EnumCreatedEffectObjects(lpCallback, pvRef, dwF);
}

HRESULT WINAPI XDinputDevice7::Escape(LPDIEFFESCAPE pEscape) {
	return xdiBase->Escape(pEscape);
}

HRESULT WINAPI XDinputDevice7::Poll(void) {
return xdiBase->Poll();
}

HRESULT WINAPI XDinputDevice7::SendDeviceData(DWORD cbObjectData, LPCDIDEVICEOBJECTDATA rgDOD, LPDWORD pdwInOut, DWORD dwF) {
	return xdiBase->SendDeviceData(cbObjectData, rgDOD, pdwInOut, dwF);
}

HRESULT WINAPI XDinputDevice7::EnumEffectsInFile(LPCWSTR lpszFileName, LPDIENUMEFFECTSINFILECALLBACK lpCallback, LPVOID pvRef, DWORD dwFlags) {
	return xdiBase->EnumEffectsInFile(lpszFileName, lpCallback, pvRef, dwFlags);
}

HRESULT WINAPI XDinputDevice7::WriteEffectToFile(LPCWSTR lpszFileName, DWORD dwEntries, LPDIFILEEFFECT rgFileEffects, DWORD dwFlags) {
	return xdiBase->WriteEffectToFile(lpszFileName, dwEntries, rgFileEffects, dwFlags);
}
