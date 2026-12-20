#include "StdAfx.h"
#include "XDInputDevice.h"
#include "XDinputDevice7.h"
#include "XDinputDeviceLegacy.h"

#define DATAFMT_CUSTOM   0
#define DATAFMT_MINIMAL  1
#define DATAFMT_EXTENDED 2

XDinputDevice::XDinputDevice(int iIndex, BOOL isAnsi) {
	logLine("[%d] new XDinputDevice%c", iIndex, isAnsi ? 'A' : 'W');

	ZeroMemory(&state, sizeof(XINPUT_STATE));
	XInputGetState(iIndex, &state);

	thisIndex = iIndex;
	IsAcquired = FALSE;
	IsAnsi = isAnsi;
	IsPolled = FALSE;
	absoluteMode = TRUE;

	for(int i = 0; i < MAX_EFFECTS; i++)
		thisEffect[i] = NULL;

	referenceCount = 0;
	dataFormatValues = NULL;
	dataFormat = DATAFMT_CUSTOM;

	AxisRangeMin = -32768;
	AxisRangeMax = +32767;
	StickDeadzone = 1000; // 10%

	// initialize all 'resting' offsets
	restingLX = restingLY = 0; // left stick
	restingRX = restingRY = 0; // right stick
	restingLT = restingRT = 0; // triggers

	AddRef();
	CenterAxes();
}

XDinputDevice::~XDinputDevice(void) {
	logLine("[%d] delete XDinputDevice", thisIndex);
}

void XDinputDevice::CenterAxes() {
	XINPUT_STATE s;

	ZeroMemory(&s, sizeof(XINPUT_STATE));
	XInputGetState(thisIndex, &s);

	restingLX = (float) (s.Gamepad.sThumbLX / 32768.0f);
	restingLY = (float) (s.Gamepad.sThumbLY / 32768.0f);
	restingRX = (float) (s.Gamepad.sThumbRX / 32768.0f);
	restingRY = (float) (s.Gamepad.sThumbRY / 32768.0f);
	restingLT = (float) (s.Gamepad.bLeftTrigger / 255.0f);
	restingRT = (float) (s.Gamepad.bRightTrigger / 255.0f);
}

void XDinputDevice::FreeEffect(const XDinputEffect& eff) {
	int index = 0;

	logTextFmt("[%d] FreeEffect: ", thisIndex);

	for(; index < MAX_EFFECTS; index++) {
		if(&eff == thisEffect[index]) {
			thisEffect[index] = NULL;
			logLine("OK!");
			return;
		}
	}

	if(index == MAX_EFFECTS)
		logLine("not found!");
}

///////////////////////////////////////////////////

extern DWORD DinputVersion;

const int objCount = 21;
const CHAR* objNameA[] = { // tszName (ANSI)
	XDOA_LX, XDOA_LY, XDOA_RX, XDOA_RY, XDOA_LT, XDOA_RT,
	XDOA_AB, XDOA_BB, XDOA_XB, XDOA_YB, XDOA_ST, XDOA_BA,
	XDOA_LB, XDOA_RB, XDOA_LS, XDOA_RS, XDOA_L2, XDOA_R2,
	XDOA_DP, XDOA_LM, XDOA_RM
};
const WCHAR* objNameW[] = { // tszName (WIDE)
	XDOW_LX, XDOW_LY, XDOW_RX, XDOW_RY, XDOW_LT, XDOW_RT,
	XDOW_AB, XDOW_BB, XDOW_XB, XDOW_YB, XDOW_ST, XDOW_BA,
	XDOW_LB, XDOW_RB, XDOW_LS, XDOW_RS, XDOW_L2, XDOW_R2,
	XDOW_DP, XDOW_LM, XDOW_RM
};
const GUID objGUID[] = { // guidType
	GUID_XAxis,  GUID_YAxis,  GUID_RxAxis, GUID_RyAxis, GUID_Slider, GUID_Slider,
	GUID_Button, GUID_Button, GUID_Button, GUID_Button, GUID_Button, GUID_Button,
	GUID_Button, GUID_Button, GUID_Button, GUID_Button, GUID_Button, GUID_Button,
	GUID_POV, XDINPUT_VIBRATOR_GUID, XDINPUT_VIBRATOR_GUID
};
const DWORD objType[] = { // dwType
	DIDFT_ABSAXIS,    DIDFT_ABSAXIS,    DIDFT_ABSAXIS,    DIDFT_ABSAXIS,    DIDFT_ABSAXIS,    DIDFT_ABSAXIS,
	DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,
	DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,  DIDFT_PSHBUTTON,
	DIDFT_POV,        DIDFT_FFACTUATOR, DIDFT_FFACTUATOR
};
const DWORD objFlags[] = { // dwFlags
	DIDOI_ASPECTPOSITION, DIDOI_ASPECTPOSITION, DIDOI_ASPECTPOSITION, DIDOI_ASPECTPOSITION, DIDOI_ASPECTPOSITION, DIDOI_ASPECTPOSITION,
	0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0,
	0, DIDOI_FFACTUATOR, DIDOI_FFACTUATOR
};
const DWORD objOffs[] = { // dwOfs
	 0,  4, 12, 16, 24, 28,
	48, 49, 50, 51, 52, 53,
	54, 55, 56, 57, 58, 59,
	32, 36, 40
};
const DWORD objFFMaxForce[] = { // dwFFMaxForce
	0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0,
	0, 65535, 65535
};
const DWORD objFFResolution[] = { // dwFFForceResolution
	0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0,
	0, 1024, 1024
};
const DWORD objPageAndUsage[] = { // dwUsagePage (HI) & dwUsage (LO)
	0x00010030, 0x00010031, 0x00010033, 0x00010034, 0x00010036, 0x00010036,
	0x00090001, 0x00090002, 0x00090003, 0x00090004, 0x00090005, 0x00090006,
	0x00090007, 0x00090008, 0x00090009, 0x0009000A, 0x0009000B, 0x0009000C,
	0x00010039, 0x000E0001, 0x000E0001
};

// objPageAndUsage values referenced from
//    HID Usages and Definitions Table v1.2
//    https://www.usb.org/sites/default/files/hut1_2.pdf

static const int IPROP_APPDATA = (int) &DIPROP_APPDATA;
static const int IPROP_AUTOCENTER = (int) &DIPROP_AUTOCENTER;
static const int IPROP_AXISMODE = (int) &DIPROP_AXISMODE;
static const int IPROP_BUFFERSIZE = (int) &DIPROP_BUFFERSIZE;
static const int IPROP_CALIBRATION = (int) &DIPROP_CALIBRATION;
static const int IPROP_CALIBRATIONMODE = (int) &DIPROP_CALIBRATIONMODE;
static const int IPROP_CPOINTS = (int) &DIPROP_CPOINTS;
static const int IPROP_DEADZONE = (int) &DIPROP_DEADZONE;
static const int IPROP_FFGAIN = (int) &DIPROP_FFGAIN;
static const int IPROP_FFLOAD = (int) &DIPROP_FFLOAD;
static const int IPROP_GETPORTDISPLAYNAME = (int) &DIPROP_GETPORTDISPLAYNAME;
static const int IPROP_GRANULARITY = (int) &DIPROP_GRANULARITY;
static const int IPROP_GUIDANDPATH = (int) &DIPROP_GUIDANDPATH;
static const int IPROP_JOYSTICKID = (int) &DIPROP_JOYSTICKID;
static const int IPROP_INSTANCENAME = (int) &DIPROP_INSTANCENAME;
static const int IPROP_KEYNAME = (int) &DIPROP_KEYNAME;
static const int IPROP_LOGICALRANGE = (int) &DIPROP_LOGICALRANGE;
static const int IPROP_PHYSICALRANGE = (int) &DIPROP_PHYSICALRANGE;
static const int IPROP_PRODUCTNAME = (int) &DIPROP_PRODUCTNAME;
static const int IPROP_RANGE = (int) &DIPROP_RANGE;
static const int IPROP_SATURATION = (int) &DIPROP_SATURATION;
static const int IPROP_SCANCODE = (int) &DIPROP_SCANCODE;
static const int IPROP_TYPENAME = (int) &DIPROP_TYPENAME;
static const int IPROP_USERNAME = (int) &DIPROP_USERNAME;
static const int IPROP_VIDPID = (int) &DIPROP_VIDPID;

///////////////////////////////////////////////////
/// IUnknown implements
ULONG WINAPI XDinputDevice::AddRef() {
	logLine("[%d] XDinputDevice::AddRef (%d)", thisIndex, referenceCount + 1);
	return ++referenceCount;
}

HRESULT WINAPI XDinputDevice::QueryInterface(REFIID riid, LPVOID *ppvObject) {
	logTextFmt("[%d] XDinputDevice::QueryInterface: ", thisIndex);
	*ppvObject = NULL;

	if(riid == IID_IDirectInputDeviceA) {
		logLine("IID_IDirectInputDeviceA");
		*ppvObject = (LPDIRECTINPUTDEVICEA) new XDinputDeviceLegacy(thisIndex, TRUE);
	} else
	if(riid == IID_IDirectInputDeviceW) {
		logLine("IID_IDirectInputDeviceW");
		*ppvObject = (LPDIRECTINPUTDEVICEW) new XDinputDeviceLegacy(thisIndex, FALSE);
	} else
	if(riid == IID_IDirectInputDevice2A) {
		logLine("IID_IDirectInputDevice2A");
		*ppvObject = (LPDIRECTINPUTDEVICE2A) new XDinputDevice(thisIndex, TRUE);
	} else
	if(riid == IID_IDirectInputDevice2W) {
		logLine("IID_IDirectInputDevice2W");
		*ppvObject = (LPDIRECTINPUTDEVICEW*) new XDinputDevice(thisIndex, FALSE);
	} else
	if(riid == IID_IDirectInputDevice7A) {
		logLine("IID_IDirectInputDevice7A");
		*ppvObject = (LPDIRECTINPUTDEVICE7A) new XDinputDevice7(thisIndex, TRUE);
	} else
	if(riid == IID_IDirectInputDevice7W) {
		logLine("IID_IDirectInputDevice7W");
		*ppvObject = (LPDIRECTINPUTDEVICE7W) new XDinputDevice7(thisIndex, FALSE);
	} else
	if(riid == IID_IDirectInputDevice8A) {
		logLine("IID_IDirectInputDevice8A");
		*ppvObject = (LPDIRECTINPUTDEVICE8A) new XDinputDevice(thisIndex, TRUE);
	} else
	if(riid == IID_IDirectInputDevice8W) {
		logLine("IID_IDirectInputDevice8W");
		*ppvObject = (LPDIRECTINPUTDEVICE8W) new XDinputDevice(thisIndex, FALSE);
	} else
	if(riid == IID_IDirectInputEffect) {
		logLine("IID_IDirectInputEffect");
		*ppvObject = (LPVOID) CreateEffect(GUID_ConstantForce, NULL, (LPDIRECTINPUTEFFECT*) ppvObject, NULL);
	} else {
		WCHAR strguid[40];
		printGUID(strguid, 40, riid);
		logLineW(strguid);
		return E_NOINTERFACE;
	}

	AddRef();
	return S_OK;
}

ULONG WINAPI XDinputDevice::Release() {
	logLine("[%d] XDinputDevice::Release", thisIndex);
	int n = --referenceCount;

	if(n <= 0)
		delete this;

	return n;
}

///////////////////////////////////////////////////
/// IDirectInputDevice8 implements
HRESULT XDinputDevice::GetCapabilities(LPDIDEVCAPS lpdiDevCaps) {
	logLine("[%d] GetCapabilities", thisIndex);

	if(lpdiDevCaps->dwSize != sizeof(DIDEVCAPS) && lpdiDevCaps->dwSize != sizeof(DIDEVCAPS_DX3)) {
		logLine("  Bad struct size");
		return DIERR_NOTINITIALIZED;
	}

	XINPUT_CAPABILITIES caps;
	ZeroMemory(&caps, sizeof(XINPUT_CAPABILITIES));

	lpdiDevCaps->dwFlags = DIDC_EMULATED;

	if(XInputGetCapabilities(thisIndex, XINPUT_FLAG_GAMEPAD, &caps) == ERROR_SUCCESS)
		lpdiDevCaps->dwFlags |= DIDC_ATTACHED;

	lpdiDevCaps->dwDevType = (DinputVersion <= 0x0700 ? DI8DEVCLASS_GAMECTRL : DI8DEVTYPE_GAMEPAD);
	lpdiDevCaps->dwAxes = 4;
	lpdiDevCaps->dwButtons = 12;
	lpdiDevCaps->dwPOVs = 1;

	if(DinputVersion >= 0x0500) {
		lpdiDevCaps->dwFlags |= DIDC_FORCEFEEDBACK;
		lpdiDevCaps->dwFFSamplePeriod = 1000;
		lpdiDevCaps->dwFFMinTimeResolution = 1000;
		lpdiDevCaps->dwFirmwareRevision = XDIVersion;
		lpdiDevCaps->dwHardwareRevision = XDIRevision;
		lpdiDevCaps->dwFFDriverVersion = XDIVersion;
	}

	return DI_OK;
}

HRESULT XDinputDevice::EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKW lpCallback, LPVOID pvRef, DWORD dwFlags) {
	logLine("[%d] EnumObjects%c", thisIndex, IsAnsi ? 'A' : 'W');

	for(int i = 0; i < objCount; i++) {
		if(IsAnsi) {
			DIDEVICEOBJECTINSTANCEA doi;

			if(DinputVersion >= 0x0500)
				doi.dwSize = sizeof(DIDEVICEOBJECTINSTANCEA);
			else
				doi.dwSize = sizeof(DIDEVICEOBJECTINSTANCE_DX3A);

			doi.guidType = objGUID[i];
			doi.dwOfs = objOffs[i];
			doi.dwType = (thisIndex << 8) | objType[i];
			doi.dwFlags = objFlags[i];
			sprintf_s(doi.tszName, MAX_PATH, objNameA[i]);

			if(DinputVersion >= 0x0500) {
				doi.dwFFMaxForce = objFFMaxForce[i];
				doi.dwFFForceResolution = objFFResolution[i];
				doi.wCollectionNumber = thisIndex;
				doi.wDesignatorIndex = 0;
				doi.wUsagePage = (WORD) (objPageAndUsage[i] >> 16);
				doi.wUsage = (WORD) objPageAndUsage[i];
				doi.dwDimension = 0;
				doi.wExponent = 0;
				doi.wReportId = 0;
			}

			if(((LPDIENUMDEVICEOBJECTSCALLBACKA) lpCallback)(&doi, pvRef) == DIENUM_STOP)
				break;
		} else {
			DIDEVICEOBJECTINSTANCEW doi;

			if(DinputVersion >= 0x0500)
				doi.dwSize = sizeof(DIDEVICEOBJECTINSTANCEW);
			else
				doi.dwSize = sizeof(DIDEVICEOBJECTINSTANCE_DX3W);

			doi.guidType = objGUID[i];
			doi.dwOfs = objOffs[i];
			doi.dwType = (thisIndex << 8) | objType[i];
			doi.dwFlags = objFlags[i];
			swprintf_s(doi.tszName, MAX_PATH, objNameW[i]);

			if(DinputVersion >= 0x0500) {
				doi.dwFFMaxForce = objFFMaxForce[i];
				doi.dwFFForceResolution = objFFResolution[i];
				doi.wCollectionNumber = thisIndex;
				doi.wDesignatorIndex = 0;
				doi.wUsagePage = (WORD) (objPageAndUsage[i] >> 16) & 0xFFFF;
				doi.wUsage = (WORD) (objPageAndUsage[i] & 0xFFFF);
				doi.dwDimension = 0;
				doi.wExponent = 0;
				doi.wReportId = 0;
			}

			if(lpCallback(&doi, pvRef) == DIENUM_STOP)
				break;
		}
	}

	return DI_OK;
}

HRESULT XDinputDevice::GetProperty(REFGUID rGuidProp, LPDIPROPHEADER diph) {
	logTextFmt("[%d] GetProperty: ", thisIndex);

	long data = ((int) diph) + diph->dwHeaderSize;
	int propertyID = (int) &rGuidProp;

	switch(propertyID) {
		case IPROP_APPDATA:     logLine("APPDATA"); return DIERR_UNSUPPORTED;
		case IPROP_CALIBRATION: logLine("CALIBRATION"); return DIERR_UNSUPPORTED;
		case IPROP_CPOINTS:     logLine("CPOINTS"); return DIERR_UNSUPPORTED;
		case IPROP_GUIDANDPATH: logLine("GUIDANDPATH"); return DIERR_UNSUPPORTED;
		case IPROP_KEYNAME:     logLine("KEYNAME"); return DIERR_UNSUPPORTED;
		case IPROP_TYPENAME:    logLine("TYPENAME"); return DIERR_UNSUPPORTED;

		case IPROP_AUTOCENTER:
			logLine("AUTOCENTER");
			setPointedDWORD(&data, DIPROPAUTOCENTER_ON);
			return DI_OK;

		case IPROP_AXISMODE:
			logLine("AXISMODE");
			setPointedDWORD(&data, DIPROPAXISMODE_ABS);
			return DI_OK;

		case IPROP_BUFFERSIZE:
			logLine("BUFFERSIZE");
			setPointedDWORD(&data, 0);
			return DI_OK;

		case IPROP_DEADZONE:
			logLine("DEADZONE");
			setPointedDWORD(&data, StickDeadzone);
			return DI_OK;

		case IPROP_FFGAIN:
			logLine("FFGAIN");
			setPointedDWORD(&data, VibGain);
			return DI_OK;

		case IPROP_FFLOAD:
			logLine("FFLOAD");
			setPointedDWORD(&data, 0);
			return DI_OK;

		case IPROP_GRANULARITY:
			logLine("GRANULARITY");
			setPointedDWORD(&data, 1);
			return DI_OK;

		case IPROP_GETPORTDISPLAYNAME:
		case IPROP_INSTANCENAME:
			logLineW(propertyID == IPROP_GETPORTDISPLAYNAME ? L"PORTDISPLAYNAME" : L"INSTANCENAME");

			if(IsAnsi) {
				CHAR* s = (CHAR*) &data;
				sprintf_s(s, MAX_PATH, XDINPUT_INSTANCENAMEA, thisIndex + 1);
			} else {
				WCHAR* s = (WCHAR*) &data;
				swprintf_s(s, MAX_PATH, XDINPUT_INSTANCENAMEW, thisIndex + 1);
			}

			return DI_OK;

		case IPROP_JOYSTICKID:
			logLine("JOYSTICKID");
			setPointedDWORD(&data, 0x0080085 + thisIndex);
			return DI_OK;

		case IPROP_LOGICALRANGE:
		case IPROP_PHYSICALRANGE:
			logLineW(propertyID == IPROP_LOGICALRANGE ? L"LOGICALRANGE" : L"PHYSICALRANGE");
			setPointedDWORD(&data, -32768);
			setPointedDWORD(&data, 32767);
			return DI_OK;

		case IPROP_PRODUCTNAME:
			logLine("PRODUCTNAME");

			if(IsAnsi) {
				CHAR* s = (CHAR*) &data;
				sprintf_s(s, MAX_PATH, XDINPUT_INSTANCENAMEA, thisIndex + 1);
			} else {
				WCHAR* s = (WCHAR*) &data;
				swprintf_s(s, MAX_PATH, XDINPUT_INSTANCENAMEW, thisIndex + 1);
			}

			return DI_OK;

		case IPROP_RANGE:
			logLine("RANGE");
			setPointedDWORD(&data, AxisRangeMin);
			setPointedDWORD(&data, AxisRangeMax);
			return DI_OK;

		case IPROP_SATURATION:
			logLine("SATURATION");
			setPointedDWORD(&data, 10000);
			return DI_OK;

		case IPROP_SCANCODE: logLine("SCANCODE"); return E_INVALIDARG;
		case IPROP_USERNAME: logLine("USERNAME"); return S_FALSE;

		case IPROP_VIDPID:
			logLine("VIDPID");
			setPointedDWORD(&data, 0x69690420);
			return DI_OK;
	}

	return DIERR_INVALIDPARAM;
}

HRESULT XDinputDevice::SetProperty(REFGUID rGuidProp, LPCDIPROPHEADER diph) {
	logTextFmt("[%d] SetProperty: ", thisIndex);

	// print method
	switch(diph->dwHow) {
		case DIPH_DEVICE:   logText("DEVICE "); break;
		case DIPH_BYID:     logTextFmt("BY_ID (0x%08X) ", diph->dwObj); break;
		case DIPH_BYOFFSET: logTextFmt("BY_OFFSET (0x%08X) ", diph->dwObj); break;
		case DIPH_BYUSAGE:  logTextFmt("BY_USAGE (0x%08X) ", diph->dwObj); break;
		default: logLine("UNKNOWN 0x%08X", diph->dwHow); return E_FAIL;
	}

	long data = ((int) diph) + diph->dwHeaderSize;
	int propertyID = (int) &rGuidProp;

	switch(propertyID) {
		case IPROP_APPDATA:         logLine("APPDATA"); return DIERR_UNSUPPORTED;
		case IPROP_AXISMODE:        logLine("AXISMODE"); return DIERR_UNSUPPORTED;
		case IPROP_CALIBRATION:     logLine("CALIBRATION"); return DIERR_UNSUPPORTED;
		case IPROP_CALIBRATIONMODE: logLine("CALIBRATIONMODE"); return DIERR_UNSUPPORTED;
		case IPROP_CPOINTS:         logLine("CPOINTS"); return DIERR_UNSUPPORTED;

		// Supported (or handled)
		case IPROP_AUTOCENTER: {
			DWORD value = getPointedDWORD(&data);
			logLine("AUTOCENTER=%s", value == DIPROPAUTOCENTER_ON ? L"ON" : L"OFF");
			CenterAxes();
			return value == DIPROPAUTOCENTER_ON ? DI_OK : DI_NOEFFECT;
		}

		case IPROP_BUFFERSIZE: {
			logLine("BUFFERSIZE");
			return DI_OK;
		}

		case IPROP_DEADZONE: {
			StickDeadzone = getPointedDWORD(&data);
			logLine("DEADZONE=%.2f", StickDeadzone / 100.0);
			return DI_OK;
		}

		case IPROP_FFGAIN: { // set this
			VibGain = getPointedDWORD(&data);
			logLine("FFGAIN=%.2f", VibGain / 100.0);
			return DI_OK;
		}

		case IPROP_INSTANCENAME:
			logLine("INSTANCENAME");
			return DI_NOEFFECT;

		case IPROP_PRODUCTNAME:
			logLine("PRODUCTNAME");
			return DI_NOEFFECT;

		case IPROP_RANGE: { // set to individual components
			AxisRangeMin = getPointedDWORD(&data);
			AxisRangeMax = getPointedDWORD(&data);
			logLine("RANGE=%d,%d", AxisRangeMin, AxisRangeMax);
			return DI_OK;
		}

		case IPROP_SATURATION: {
			DWORD sat = getPointedDWORD(&data);
			logLine("SATURATION=%.2d", sat / 100.0);
			return DI_OK;
		}
	}

	logLine(" Unknown");
	return E_FAIL;
}

HRESULT XDinputDevice::Acquire(void) {
	if(IsAcquired)
		return S_FALSE;

	logLine("[%d] Acquire", thisIndex);
	IsAcquired = TRUE;
	return DI_OK;
}

HRESULT XDinputDevice::Unacquire(void) {
	if(!IsAcquired)
		return DI_NOEFFECT;

	logLine("[%d] Unacquire", thisIndex);
	IsAcquired = FALSE;
	return DI_OK;
}

HRESULT XDinputDevice::GetDeviceState(DWORD cbData, LPVOID lpvData) {
	//logLine("[%d] GetDeviceState", thisIndex); // too spammy
	Poll();

	float dz = StickDeadzone / 10000.f;
	float valueLX = limitValue(-1, 1, SmoothingFunction(state.Gamepad.sThumbLX / 32768.0f, dz) - restingLX);
	float valueLY = limitValue(-1, 1, SmoothingFunction(state.Gamepad.sThumbLY / 32768.0f, dz) - restingLY);
	float valueRX = limitValue(-1, 1, SmoothingFunction(state.Gamepad.sThumbRX / 32768.0f, dz) - restingRX);
	float valueRY = limitValue(-1, 1, SmoothingFunction(state.Gamepad.sThumbRY / 32768.0f, dz) - restingRY);
	float valueLT = limitValue( 0, 1, SmoothingFunction(state.Gamepad.bLeftTrigger / 255.0f, dz) - restingLT);
	float valueRT = limitValue( 0, 1, SmoothingFunction(state.Gamepad.bRightTrigger / 255.0f, dz) - restingRT);
	LONG lx, ly, rx, ry, lt, rt;
	DWORD pov;
	BYTE btn[32] = {0};
	int i;

	// Map sticks to the caller's desired ranges
	if(state.Gamepad.sThumbLX < 0)
		lx = (LONG) lerp(0, AxisRangeMin, -valueLX);
	else
		lx = (LONG) lerp(0, AxisRangeMax, valueLX);

	if(state.Gamepad.sThumbLY < 0)
		ly = (LONG) lerp(0, AxisRangeMax, -valueLY);
	else
		ly = (LONG) lerp(0, AxisRangeMin, valueLY);

	if(state.Gamepad.sThumbRX < 0)
		rx = (LONG) lerp(0, AxisRangeMin, -valueRX);
	else
		rx = (LONG) lerp(0, AxisRangeMax, valueRX);

	if(state.Gamepad.sThumbRY < 0)
		ry = (LONG) lerp(0, AxisRangeMax, -valueRY);
	else
		ry = (LONG) lerp(0, AxisRangeMin, valueRY);

	// ...same for triggers
	lt = (LONG) lerp(0, AxisRangeMax, valueLT);
	rt = (LONG) lerp(0, AxisRangeMax, valueRT);

	// Set POV direction
	switch(state.Gamepad.wButtons & 15) {
		case (XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_RIGHT):
			pov = 4500;
			break;

		case (XINPUT_GAMEPAD_DPAD_RIGHT | XINPUT_GAMEPAD_DPAD_DOWN):
			pov = 13500;
			break;

		case (XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_LEFT):
			pov = 22500;
			break;

		case (XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_UP):
			pov = 31500;
			break;

		case XINPUT_GAMEPAD_DPAD_UP:
			pov = 0;
			break;

		case XINPUT_GAMEPAD_DPAD_RIGHT:
			pov = 9000;
			break;

		case XINPUT_GAMEPAD_DPAD_DOWN:
			pov = 18000;
			break;

		case XINPUT_GAMEPAD_DPAD_LEFT:
			pov = 27000;
			break;

		default:
			pov = -1;
			break;
	}

	// Fill in pressed buttons
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_A)
		btn[0] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_B)
		btn[1] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_X)
		btn[2] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_Y)
		btn[3] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_START)
		btn[4] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_BACK)
		btn[5] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER)
		btn[6] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER)
		btn[7] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB)
		btn[8] = 128;
	if(state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB)
		btn[9] = 128;

	// Map triggers to buttons 11 & 12
	if(valueLT >= 0.8f)
		btn[10] = 128;

	if(valueRT >= 0.8f)
		btn[11] = 128;

	IsPolled = FALSE;

	// Copy results manually because array pointers screw this up
	if(dataFormat == DATAFMT_MINIMAL) {
		LPDIJOYSTATE d = (LPDIJOYSTATE) lpvData;
		ZeroMemory(&d, sizeof(DIJOYSTATE));

		d->lX = lx;
		d->lY = ly;
		d->lRx = rx;
		d->lRy = ry;
		d->rglSlider[0] = lt;
		d->rglSlider[1] = rt;
		d->rgdwPOV[0] = pov;

		for(i = 0; i < 12; i++)
			d->rgbButtons[i] = btn[i];

		return DI_OK;
	}

	if(dataFormat == DATAFMT_EXTENDED) {
		LPDIJOYSTATE2 d = (LPDIJOYSTATE2) lpvData;
		ZeroMemory(&d, sizeof(DIJOYSTATE2));

		d->lX = lx;
		d->lY = ly;
		d->lRx = rx;
		d->lRy = ry;
		d->rglSlider[0] = lt;
		d->rglSlider[1] = rt;
		d->rgdwPOV[0] = pov;

		for(i = 0; i < 12; i++)
			d->rgbButtons[i] = btn[i];

		return DI_OK;
	}

	return E_FAIL;
}

HRESULT XDinputDevice::GetDeviceData(DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD) {
	logLine("[%d] GetDeviceData", thisIndex);
	return DIERR_NOTBUFFERED;
}

HRESULT XDinputDevice::SetDataFormat(LPCDIDATAFORMAT lpFormat) {
	logTextFmt("[%d] SetDataFormat: ", thisIndex);

	if(lpFormat->dwSize != sizeof(DIDATAFORMAT)) {
		logLine("Bad struct size!");
		return DIERR_NOTINITIALIZED;
	}

	absoluteMode = (lpFormat->dwFlags == DIDF_ABSAXIS);

	if(
		lpFormat->dwSize == c_dfDIJoystick.dwSize &&
		lpFormat->dwDataSize == c_dfDIJoystick.dwDataSize &&
		lpFormat->dwObjSize == c_dfDIJoystick.dwObjSize &&
		lpFormat->dwNumObjs == c_dfDIJoystick.dwNumObjs &&
		lpFormat->dwFlags == c_dfDIJoystick.dwFlags
	) {
		logLine("Minimal");
		dataFormat = DATAFMT_MINIMAL;
		return DI_OK;
	}

	if(
		lpFormat->dwSize == c_dfDIJoystick2.dwSize &&
		lpFormat->dwDataSize == c_dfDIJoystick2.dwDataSize &&
		lpFormat->dwObjSize == c_dfDIJoystick2.dwObjSize &&
		lpFormat->dwNumObjs == c_dfDIJoystick2.dwNumObjs &&
		lpFormat->dwFlags == c_dfDIJoystick2.dwFlags
	) {
		logLine("Extended");
		dataFormat = DATAFMT_EXTENDED;
		return DI_OK;
	}

	DWORD i;

	logLine("Custom");
	dataFormatValues = new DIOBJECTDATAFORMAT[lpFormat->dwNumObjs];
	dataFormat = DATAFMT_CUSTOM;

	for(i = 0; i < lpFormat->dwNumObjs; i++)
		dataFormatValues[i] = lpFormat->rgodf[i];

	return DI_OK;
}

HRESULT XDinputDevice::SetEventNotification(HANDLE) {
	logLine("[%d] SetEventNotification", thisIndex);
	return DI_POLLEDDEVICE; // this is a polled device and supports no notifications
}

HRESULT XDinputDevice::SetCooperativeLevel(HWND hwnd, DWORD dwFlags) {
	logTextFmt("[%d] SetCooperativeLevel: hwnd=0x%08X", thisIndex, hwnd);

	if(dwFlags) {
		logTextFmt(" flags=", dwFlags);
		if(dwFlags & DISCL_EXCLUSIVE)    logText(" EXCLUSIVE");
		if(dwFlags & DISCL_NONEXCLUSIVE) logText(" NONEXCLUSIVE");
		if(dwFlags & DISCL_FOREGROUND)   logText(" FOREGROUND");
		if(dwFlags & DISCL_BACKGROUND)   logText(" BACKGROUND");
		if(dwFlags & DISCL_NOWINKEY)     logText(" NOWINKEY");
	}

	logLine("");

	if(hwnd == NULL)
		return E_HANDLE;

	return DI_OK;
}

HRESULT XDinputDevice::GetObjectInfo(LPDIDEVICEOBJECTINSTANCEW pdidoi, DWORD dwObj, DWORD dwHow) {
	logTextFmt("[%d] GetObjectInfo: ", thisIndex);

	if(IsAnsi) {
		LPDIDEVICEOBJECTINSTANCEA doi = (LPDIDEVICEOBJECTINSTANCEA) pdidoi;

		if(DinputVersion >= 0x0500 && doi->dwSize != sizeof(DIDEVICEOBJECTINSTANCEA))
			return DIERR_NOTINITIALIZED;
		else
		if(DinputVersion < 0x0500 && doi->dwSize != sizeof(DIDEVICEOBJECTINSTANCE_DX3A))
			return DIERR_NOTINITIALIZED;

		switch(dwHow) {
			case DIPH_DEVICE:
				logLine("DEVICE");
				return DIERR_OBJECTNOTFOUND;

			case DIPH_BYOFFSET: {
				int item;
				logLine("BY_OFFSET");

				for(item = 0; item < objCount; item++) {
					if(objOffs[item] != dwObj)
						continue;

					doi->guidType = objGUID[item];
					doi->dwOfs = objOffs[item];
					doi->dwType = (thisIndex << 8) | objType[item];
					doi->dwFlags = objFlags[item];
					sprintf_s(doi->tszName, MAX_PATH, objNameA[item]);

					if(DinputVersion >= 0x0500) {
						doi->dwFFMaxForce = objFFMaxForce[item];
						doi->dwFFForceResolution = objFFResolution[item];
						doi->wCollectionNumber = thisIndex;
						doi->wDesignatorIndex = 0;
						doi->wUsagePage = (WORD) (objPageAndUsage[item] >> 16);
						doi->wUsage = (WORD) (objPageAndUsage[item] & 0xFFFF);
						doi->dwDimension = 0;
						doi->wExponent = 0;
						doi->wReportId = 0;
					}

					logLine("  0x%08X: %s", doi->dwOfs, doi->tszName);
					return DI_OK;
				}

				doi->guidType = GUID_NULL;
				doi->dwOfs = dwObj;
				doi->dwType = DIDFT_NODATA;
				doi->dwFlags = 0;
				sprintf_s(doi->tszName, MAX_PATH, XDOA_UNDEF);

				if(DinputVersion >= 0x0500) {
					doi->dwFFMaxForce = 0;
					doi->dwFFForceResolution = 0;
					doi->wCollectionNumber = 0;
					doi->wDesignatorIndex = 0;
					doi->wUsagePage = 0;
					doi->wUsage = 0;
					doi->dwDimension = 0;
					doi->wExponent = 0;
					doi->wReportId = 0;
				}

				logLine("  0x%08X: Not found", dwObj);
				return DIERR_OBJECTNOTFOUND;
			}

			case DIPH_BYID:
				logLine("BY_ID");
				return DIERR_OBJECTNOTFOUND;

			case DIPH_BYUSAGE:
				logLine("BY_USAGE");
				return DIERR_OBJECTNOTFOUND;
		}
	} else {
		LPDIDEVICEOBJECTINSTANCEW doi = (LPDIDEVICEOBJECTINSTANCEW) pdidoi;

		if(DinputVersion >= 0x0500 && doi->dwSize != sizeof(DIDEVICEOBJECTINSTANCEW))
			return DIERR_NOTINITIALIZED;
		else
		if(DinputVersion < 0x0500 && doi->dwSize != sizeof(DIDEVICEOBJECTINSTANCE_DX3W))
			return DIERR_NOTINITIALIZED;

		switch(dwHow) {
			case DIPH_DEVICE:
				logLine("DEVICE");
				return DIERR_OBJECTNOTFOUND;

			case DIPH_BYOFFSET: {
				int item;
				logLine("BY_OFFSET");

				for(item = 0; item < objCount; item++) {
					if(objOffs[item] != dwObj)
						continue;

					doi->guidType = objGUID[item];
					doi->dwOfs = objOffs[item];
					doi->dwType = (thisIndex << 8) | objType[item];
					doi->dwFlags = objFlags[item];
					swprintf_s(doi->tszName, MAX_PATH, objNameW[item]);

					if(DinputVersion >= 0x0500) {
						doi->dwFFMaxForce = objFFMaxForce[item];
						doi->dwFFForceResolution = objFFResolution[item];
						doi->wCollectionNumber = thisIndex;
						doi->wDesignatorIndex = 0;
						doi->wUsagePage = (WORD) (objPageAndUsage[item] >> 16);
						doi->wUsage = (WORD) (objPageAndUsage[item] & 0xFFFF);
						doi->dwDimension = 0;
						doi->wExponent = 0;
						doi->wReportId = 0;
					}

					logLine("  0x%08X: %s\n", doi->dwOfs, doi->tszName);
					return DI_OK;
				}

				doi->guidType = GUID_NULL;
				doi->dwOfs = dwObj;
				doi->dwType = DIDFT_NODATA;
				doi->dwFlags = 0;
				swprintf_s(doi->tszName, MAX_PATH, XDOW_UNDEF);

				if(DinputVersion >= 0x0500) {
					doi->dwFFMaxForce = 0;
					doi->dwFFForceResolution = 0;
					doi->wCollectionNumber = 0;
					doi->wDesignatorIndex = 0;
					doi->wUsagePage = 0;
					doi->wUsage = 0;
					doi->dwDimension = 0;
					doi->wExponent = 0;
					doi->wReportId = 0;
				}

				logLine("  0x%08X: Not found\n", dwObj);
				return DIERR_OBJECTNOTFOUND;
			}

			case DIPH_BYID:
				logLine("BY_ID");
				return DIERR_OBJECTNOTFOUND;

			case DIPH_BYUSAGE:
				logLine("BY_USAGE");
				return DIERR_OBJECTNOTFOUND;
		}
	}

	return DIERR_INVALIDPARAM;
}

HRESULT XDinputDevice::GetDeviceInfo(LPDIDEVICEINSTANCEW lpdi) {
	logLine("[%d] GetDeviceInfo", thisIndex);

	if(lpdi == NULL)
		return E_POINTER;

	if(IsAnsi) {
		LPDIDEVICEINSTANCEA di = (LPDIDEVICEINSTANCEA) lpdi;

		if(di->dwSize != sizeof(DIDEVICEINSTANCEA) && di->dwSize != sizeof(DIDEVICEINSTANCE_DX3A))
			return DIERR_NOTINITIALIZED;

		XDINPUT_CONTROLLER_GUID(di->guidInstance, thisIndex);
		di->guidProduct = XDINPUT_PRODUCT_GUID;
		di->dwDevType = DIDEVTYPE_HID | DI8DEVCLASS_GAMECTRL;
		if(DinputVersion <= 0x0700) di->dwDevType |= DI8DEVTYPE_GAMEPAD;
		sprintf_s(di->tszInstanceName, MAX_PATH, XDINPUT_INSTANCENAMEA, thisIndex + 1);
		sprintf_s(di->tszProductName, MAX_PATH, XDINPUT_PRODUCTNAMEA, thisIndex + 1);

		if(DinputVersion >= 0x0500) {
			di->guidFFDriver = XDINPUT_VIBRATOR_GUID;
			di->wUsagePage = 0x01; // HID Generic Desktop page
			di->wUsage = 0x05; // HID Gamepad
		}

		return DI_OK;
	}

	LPDIDEVICEINSTANCEW di = (LPDIDEVICEINSTANCEW) lpdi;

	if(di->dwSize != sizeof(DIDEVICEINSTANCEW) && di->dwSize != sizeof(DIDEVICEINSTANCE_DX3W))
		return DIERR_NOTINITIALIZED;

	XDINPUT_CONTROLLER_GUID(di->guidInstance, thisIndex);
	di->guidProduct = XDINPUT_PRODUCT_GUID;
	di->dwDevType = DIDEVTYPE_HID | DI8DEVCLASS_GAMECTRL;
	if(DinputVersion <= 0x0700) di->dwDevType |= DI8DEVTYPE_GAMEPAD;
	swprintf_s(di->tszInstanceName, MAX_PATH, XDINPUT_INSTANCENAMEW, thisIndex + 1);
	swprintf_s(di->tszProductName, MAX_PATH, XDINPUT_PRODUCTNAMEW, thisIndex + 1);

	if(DinputVersion >= 0x0500) {
		di->guidFFDriver = XDINPUT_VIBRATOR_GUID;
		di->wUsage = di->wUsagePage = 0;
	}

	return DI_OK;
}

HRESULT XDinputDevice::RunControlPanel(HWND, DWORD) {
	logLine("[%d] RunControlPanel", thisIndex);
	return E_FAIL;
}

HRESULT XDinputDevice::Initialize(HINSTANCE, DWORD, REFGUID) {
	logLine("[%d] Initialize", thisIndex);
	return DI_OK;
}

HRESULT XDinputDevice::CreateEffect(REFGUID rGuid, LPCDIEFFECT lpEff, LPDIRECTINPUTEFFECT *lpDeff, LPUNKNOWN pUnkOuter) {
	logTextFmt("[%d] CreateEffect: ", thisIndex);
	XDinputEffect* eff = NULL;
	int slotIndex = 0;

	// Find a free slot
	for(; slotIndex < MAX_EFFECTS; slotIndex++)
		if(thisEffect[slotIndex] == NULL) break;

	if(slotIndex == MAX_EFFECTS) {
		logLine("no free slots");
		return DIERR_DEVICEFULL;
	}

	if(rGuid == GUID_ConstantForce) {
		logText("Constant Force");
		eff = new XDinputConstantForceEffect(this, thisIndex);
	} else
	if(rGuid == GUID_RampForce)    logText("Ramp Force"); else
	if(rGuid == GUID_Square)       logText("Square"); else
	if(rGuid == GUID_Sine)         logText("Sine"); else
	if(rGuid == GUID_Triangle)     logText("Triangle"); else
	if(rGuid == GUID_SawtoothUp)   logText("Sawtooth Up"); else
	if(rGuid == GUID_SawtoothDown) logText("Sawtooth Down"); else
	if(rGuid == GUID_Spring)       logText("Spring"); else
	if(rGuid == GUID_Damper)       logText("Damper"); else
	if(rGuid == GUID_Inertia)      logText("Inertia"); else
	if(rGuid == GUID_Friction)     logText("Friction"); else
	if(rGuid == GUID_CustomForce)  logText("Custom Force");
	else {
		logText("Invalid");
		*lpDeff = NULL;
		return DIERR_INVALIDPARAM;
	}

	logLine(", slot %d", slotIndex);

	// Print effect data
	if(lpEff) {
		logLine("  dwSize: %d", lpEff->dwSize);
		logLine("  dwFlags: 0x%08X", lpEff->dwFlags);

		if(lpEff->dwFlags & DIEFF_CARTESIAN)     logLine("    DIEFF_CARTESIAN");
		if(lpEff->dwFlags & DIEFF_OBJECTIDS)     logLine("    DIEFF_OBJECTIDS");
		if(lpEff->dwFlags & DIEFF_OBJECTOFFSETS) logLine("    DIEFF_OBJECTOFFSETS");
		if(lpEff->dwFlags & DIEFF_POLAR)         logLine("    DIEFF_POLAR");
		if(lpEff->dwFlags & DIEFF_SPHERICAL)     logLine("    DIEFF_SPHERICAL");

		logText("  dwDuration: ");
		if(lpEff->dwDuration == INFINITE)
			logLine("INFINITE");
		else
			logLine("%dus", lpEff->dwDuration);

		logLine("  dwSamplePeriod: %d", lpEff->dwSamplePeriod);
		logLine("  dwGain: %d", lpEff->dwGain);
		logLine("  dwTriggerButton: 0x%08X", lpEff->dwTriggerButton);

		logText("  dwTriggerRepeatInterval: ");
		if(lpEff->dwTriggerRepeatInterval == INFINITE)
			logLine("NONE");
		else
			logLine("%dus", lpEff->dwTriggerRepeatInterval);

		int numAxes = lpEff->cAxes;
		logLine("  cAxes: %d", numAxes);

		logText("  rgdwAxes: [");
		for(int i = 0; i < numAxes; i++) {
			if(i) logText(", ");
			logTextFmt("0x%08X", lpEff->rgdwAxes[i]);
		}
		logLine("]");

		logText("  rglDirection: [");
		for(int i = 0; i < numAxes; i++) {
			if(i) logText(", ");
			logTextFmt("0x%08X", lpEff->rglDirection[i]);
		}
		logLine("]");

		if(lpEff->lpEnvelope) {
			logLine("  lpEnvelope: attack %d %dus -> fade %d %dus",
				lpEff->lpEnvelope->dwAttackLevel, lpEff->lpEnvelope->dwAttackTime,
				lpEff->lpEnvelope->dwFadeLevel, lpEff->lpEnvelope->dwFadeTime);
		}

		logLine("  dwStartDelay: %dus", lpEff->dwStartDelay);
	}

	if(eff == NULL)
		eff = new XDinputEffect(this, rGuid, "NullEffect", L"NullEffect");

	*lpDeff = thisEffect[slotIndex] = eff;
	return DI_OK;
}

HRESULT XDinputDevice::EnumEffects(LPDIENUMEFFECTSCALLBACKW lpCallback, LPVOID pvRef, DWORD dwEffType) {
	logLine("[%d] EnumEffects", thisIndex);

	if(dwEffType > DIEFT_CONSTANTFORCE)
		return DI_OK;

	if(IsAnsi) {
		DIEFFECTINFOA ei;
		ei.dwSize = sizeof(DIEFFECTINFOA);
		ei.guid = GUID_ConstantForce;
		ei.dwEffType = DIEFT_CONSTANTFORCE;
		ei.dwStaticParams = DIEP_TYPESPECIFICPARAMS;
		ei.dwDynamicParams = DIEP_DIRECTION;
		sprintf_s(ei.tszName, MAX_PATH, XDINPUT_EFFECTNAMEA);

		((LPDIENUMEFFECTSCALLBACKA) lpCallback)(&ei, pvRef);
	} else {
		DIEFFECTINFOW ei;
		ei.dwSize = sizeof(DIEFFECTINFOA);
		ei.guid = GUID_ConstantForce;
		ei.dwEffType = DIEFT_CONSTANTFORCE;
		ei.dwStaticParams = DIEP_TYPESPECIFICPARAMS;
		ei.dwDynamicParams = DIEP_DIRECTION;
		swprintf_s(ei.tszName, MAX_PATH, XDINPUT_EFFECTNAMEW);

		((LPDIENUMEFFECTSCALLBACKW) lpCallback)(&ei, pvRef);
	}

	return DI_OK;
}

HRESULT XDinputDevice::GetEffectInfo(LPDIEFFECTINFOW, REFGUID) {
	logLine("[%d] GetEffectInfo", thisIndex);
	return E_FAIL;
}

HRESULT XDinputDevice::GetForceFeedbackState(LPDWORD) {
	logLine("[%d] GetForceFeedbackState", thisIndex);
	return E_FAIL;
}

HRESULT XDinputDevice::SendForceFeedbackCommand(DWORD dwFlags) {
	int i;

	logTextFmt("[%d] SendForceFeedbackCommand: ", thisIndex);
	if(dwFlags & DISFFC_CONTINUE) logLine("CONTINUE");
	if(dwFlags & DISFFC_PAUSE) logLine("PAUSE");
	if(dwFlags & DISFFC_RESET) logLine("RESET");
	if(dwFlags & DISFFC_SETACTUATORSOFF) logLine("SETACTUATORSOFF");
	if(dwFlags & DISFFC_SETACTUATORSON) logLine("SETACTUATORSON");
	if(dwFlags & DISFFC_STOPALL) logLine("STOPALL");

	if(dwFlags & (DISFFC_RESET | DISFFC_STOPALL | DISFFC_PAUSE | DISFFC_SETACTUATORSOFF))
		for(i = 0; i < MAX_EFFECTS; i++)
			if(thisEffect[i]) thisEffect[i]->Stop();

	if(dwFlags & DISFFC_RESET) {
		for(i = 0; i < MAX_EFFECTS; i++) {
			if(thisEffect[i]) delete thisEffect[i]; // should call to unlink
			//thisEffect[i] = NULL;
		}

		return (i == 0 ? DI_NOEFFECT : DI_OK);
	}

	if(dwFlags & DISFFC_SETACTUATORSON)
		for(i = 0; i < MAX_EFFECTS; i++)
			if(thisEffect[i]) thisEffect[i]->Start(0, 0);
	else
	if(dwFlags & DISFFC_SETACTUATORSOFF)
		for(i = 0; i < MAX_EFFECTS; i++)
			if(thisEffect[i]) thisEffect[i]->Enabled = FALSE;

	return (i == 0 ? DI_NOEFFECT : DI_OK);
}

HRESULT XDinputDevice::EnumCreatedEffectObjects(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK lpCallback, LPVOID pvRef, DWORD) {
	logLine("[%d] EnumCreatedEffectObjects", thisIndex);

	for(int i = 0; i < MAX_EFFECTS; i++) {
		XDinputEffect* eff = thisEffect[i];

		if(eff == NULL) continue;

		if(lpCallback(eff, pvRef) == DIENUM_STOP)
			break;
	}

	return DI_OK;
}

HRESULT XDinputDevice::Escape(LPDIEFFESCAPE) {
	logLine("[%d] Escape", thisIndex);
	return DIERR_READONLY;
}

HRESULT XDinputDevice::Poll(void) {
	if(IsPolled)
		return DI_OK;

	IsPolled = TRUE;
	return (XInputGetState(thisIndex, &state) == ERROR_DEVICE_NOT_CONNECTED ? DIERR_INPUTLOST : DI_OK);
}

HRESULT XDinputDevice::SendDeviceData(DWORD, LPCDIDEVICEOBJECTDATA, LPDWORD, DWORD) {
	logLine("[%d] SendDeviceData", thisIndex);
	return DIERR_UNSUPPORTED;
}

HRESULT XDinputDevice::EnumEffectsInFile(LPCWSTR, LPDIENUMEFFECTSINFILECALLBACK, LPVOID, DWORD) {
	logLine("[%d] EnumEffectsInFile", thisIndex);
	return E_FAIL;
}

HRESULT XDinputDevice::WriteEffectToFile(LPCWSTR, DWORD, LPDIFILEEFFECT, DWORD) {
	logLine("[%d] WriteEffectToFile", thisIndex);
	return E_FAIL;
}

HRESULT XDinputDevice::BuildActionMap(LPDIACTIONFORMATW, LPCWSTR, DWORD) {
	logLine("[%d] BuildActionMap", thisIndex);
	return E_FAIL;
}

HRESULT XDinputDevice::SetActionMap(LPDIACTIONFORMATW, LPCWSTR, DWORD) {
	logLine("[%d] SetActionMap", thisIndex);
	return E_FAIL;
}

HRESULT XDinputDevice::GetImageInfo(LPDIDEVICEIMAGEINFOHEADERW) {
	logLine("[%d] GetImageInfo", thisIndex);
	return E_FAIL;
}
