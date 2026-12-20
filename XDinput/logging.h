#pragma once
#include "stdafx.h"

void logOpenW(const wchar_t* fileName);
void logTextW(const wchar_t* text);
void logTextFmtW(const wchar_t* fmt, ...);
void logLineW(const wchar_t* fmt, ...);
void logClose();

#define logOpen(x) logOpenW(TEXT(x))
#define logTextFmt(x, ...) logTextFmtW(TEXT(x), __VA_ARGS__)
#define logText(x) logTextW(TEXT(x))
#define logLine(x, ...) logLineW(TEXT(x), __VA_ARGS__)
