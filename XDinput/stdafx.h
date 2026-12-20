// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once

#include "targetver.h"

#define WIN32_LEAN_AND_MEAN        // Exclude rarely-used stuff from Windows headers
#define DIRECTINPUT_VERSION 0x0800 // Target DirectInput version

// Windows Header Files
#include <Unknwn.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <math.h>

#include <XInput.h>
#pragma comment(lib, "Xinput.lib")

#include <dinput.h>
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "dinput8.lib")

// Some hack trick to export functions with unmangled names
#define C_EXPORT comment(linker, "/EXPORT:" __FUNCTION__ "=" __FUNCDNAME__)

// Some defines
#define XDINPUT_GUID_DATA1 0x54414320L  // 'TAC '
#define XDINPUT_GUID_DATA2 0x2020       // '  '
#define XDINPUT_GUID_DATA3 0x4000       // GUID Class 4 + type or controller ID
#define XDINPUT_GUID_DATA4 {'X', 'D', 'I', 'N', 'P', 'U', 'T', 0}

#include "stringdefs.h"
#include "logging.h"

static int XDIVersion = 0x20261220;
static int XDIRevision = 0xB000B1E5;

// Our GUIDs
static GUID XDINPUT_CONTROLLER_GUID = {
	XDINPUT_GUID_DATA1,
	XDINPUT_GUID_DATA2,
	XDINPUT_GUID_DATA3,
	XDINPUT_GUID_DATA4
};

static GUID XDINPUT_VIBRATOR_GUID = {
	XDINPUT_GUID_DATA1,
	XDINPUT_GUID_DATA2,
	XDINPUT_GUID_DATA3 | 0x0100,
	XDINPUT_GUID_DATA4
};

static GUID XDINPUT_PRODUCT_GUID = {
	XDINPUT_GUID_DATA1,
	XDINPUT_GUID_DATA2,
	XDINPUT_GUID_DATA3 | 0x0F00,
	XDINPUT_GUID_DATA4
};

// Utility macros
#define XDINPUT_IS_CONTROLLER_GUID(x) (x).Data1 == XDINPUT_GUID_DATA1 && (x).Data2 == XDINPUT_GUID_DATA2 && ((x).Data3 & 0xFFF0) == XDINPUT_GUID_DATA3
#define XDINPUT_GETCONTROLLER(x) ((x).Data3 & 15)
#define XDINPUT_CONTROLLER_GUID(x, y) (x) = XDINPUT_CONTROLLER_GUID; (x).Data3 += (y)

// Global variables
extern LONG leftMotor[4];  // These are modified by XDinputEffect and read by DeviceStatus
extern LONG rightMotor[4]; //   to display vibration. One for each controller.
extern DWORD DinputVersion;

// Linear Interpolate
static float lerp(int v0, int v1, float t) {
	return (1 - t) * v0 + t * v1;
}

// Limits a value
static float limitValue(float min, float max, float value) {
	if(value < min) return min;
	if(value > max) return max;
	return value;
}

// Smoothing function for analog values
static float SmoothingFunction(float value, float deadzone) {
	if(deadzone == 0)
		return value;

	float smoothed = powf(abs(value), 1 + (deadzone * 25));
	return (value < 0 ? -1 : 1) * smoothed;
}

// Prints a GUID
static void printGUID(WCHAR* str, int length, REFGUID guid) {
	int pos = 0;

	pos += swprintf_s(str, length, L"{%08X-%04X-%04X-", guid.Data1, guid.Data2, guid.Data3);

	for(int i = 0; i < 8; i++)
		pos += swprintf_s(str + pos, length - pos, L"%02X", guid.Data4[i]);

	swprintf_s(str + pos, length - pos, L"}");
}

// Pointer magic!
/*   Reads or Writes a value from the address pointed to by 'ptr'
		and advances the pointer by the size of 'type' */
#define DeclarePointerMagic(type) static type getPointed##type(long* ptr) {\
	type x = (type) (*(long*) *ptr);\
	*ptr += sizeof(type);\
	return x;\
}\
\
static void setPointed##type(long* ptr, type value) {\
	*(long*) *ptr = value;\
	*ptr += sizeof(type);\
}

DeclarePointerMagic(BYTE)
DeclarePointerMagic(WORD)
DeclarePointerMagic(DWORD)
DeclarePointerMagic(LONG)
