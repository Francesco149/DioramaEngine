/* win32.h — the Win32 surface port modules use. On the mingw build this is <windows.h>;
 * the host unit suite gets a small POSIX-backed stand-in (src/host/win32_host.h) so modules
 * that mirror retail's Win32 calls one-for-one stay testable under ASan. */
#pragma once
#ifdef _WIN32
#include <windows.h>
#include <mbstring.h>
#include <mbctype.h>
#else
#include "host/win32_host.h"
#endif
