#include "stdafx.h"
#include "logging.h"
#include <share.h>

FILE* logFile = NULL;

void logOpenW(const wchar_t* filename) {
	if(logFile) logClose();
	logFile = _wfsopen(filename, L"w", _SH_DENYWR);
}

void logClose() {
	if(!logFile) return;
	fflush(logFile);
	fclose(logFile);
}

void logTextW(const wchar_t* text) {
	if(logFile)
		fputws(text, logFile);
	fputws(text, stdout);
}

void logTextFmtW(const wchar_t* fmt, ...) {
	WCHAR buf[4096];
	va_list args;

	va_start(args, fmt);
	vswprintf_s(buf, fmt, args);
	va_end(args);

	logTextW(buf);
}

void logLineW(const wchar_t* fmt, ...) {
	WCHAR buf[4096];
	va_list args;

	va_start(args, fmt);
	vswprintf_s(buf, fmt, args);
	va_end(args);

	logTextW(buf);
	logTextW(L"\n");
}
