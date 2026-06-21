/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file serial_win32.c
 * \brief Win32 serial backend (CreateFile + DCB + COMMTIMEOUTS). Compiles to
 *        real code only under _WIN32; on POSIX the whole file is empty, so the
 *        POSIX build never needs a Windows compiler. The code below is kept
 *        syntactically self-contained so it builds with MinGW/MSVC as-is.
 *
 * Note: a device name like "COM12" needs the "\\\\.\\" prefix to address ports
 * above COM9, so we always prepend it.
 */
#include "serial.h"

#if defined(_WIN32)

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct serial_port { HANDLE h; };

serial_port *serial_open(const char *device, int baud)
{
    /* "\\.\COMxx" handles COM10+ as well as COM1..9. */
    char path[64];
    _snprintf(path, sizeof path, "\\\\.\\%s", device);

    HANDLE h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return NULL;

    DCB dcb;
    memset(&dcb, 0, sizeof dcb);
    dcb.DCBlength = sizeof dcb;
    if (!GetCommState(h, &dcb)) {
        CloseHandle(h); return NULL;
    }
    dcb.BaudRate = (DWORD)baud;
    dcb.ByteSize = 8;
    dcb.Parity   = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary  = TRUE;
    dcb.fParity  = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl  = DTR_CONTROL_ENABLE;
    dcb.fRtsControl  = RTS_CONTROL_ENABLE;
    dcb.fOutX = FALSE;
    dcb.fInX  = FALSE;
    if (!SetCommState(h, &dcb)) {
        CloseHandle(h); return NULL;
    }

    /* Read returns after at most ~2 s of inactivity; writes don't time out. */
    COMMTIMEOUTS to;
    memset(&to, 0, sizeof to);
    to.ReadIntervalTimeout         = 50;
    to.ReadTotalTimeoutConstant    = 2000;
    to.ReadTotalTimeoutMultiplier  = 10;
    to.WriteTotalTimeoutConstant   = 0;
    to.WriteTotalTimeoutMultiplier = 0;
    if (!SetCommTimeouts(h, &to)) {
        CloseHandle(h); return NULL;
    }
    PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR);

    serial_port *p = (serial_port *)malloc(sizeof *p);
    if (!p) { CloseHandle(h); return NULL; }
    p->h = h;
    return p;
}

long serial_write(serial_port *p, const void *buf, size_t len)
{
    if (!p) return -1;
    const char *b = (const char *)buf;
    size_t done = 0;
    while (done < len) {
        DWORD wrote = 0;
        if (!WriteFile(p->h, b + done, (DWORD)(len - done), &wrote, NULL))
            return -1;
        if (wrote == 0)
            break;
        done += wrote;
    }
    return (long)done;
}

long serial_read(serial_port *p, void *buf, size_t len)
{
    if (!p) return -1;
    DWORD got = 0;
    if (!ReadFile(p->h, buf, (DWORD)len, &got, NULL))
        return -1;
    return (long)got;   /* 0 == timeout */
}

void serial_close(serial_port *p)
{
    if (!p) return;
    CloseHandle(p->h);
    free(p);
}

#endif /* _WIN32 */
