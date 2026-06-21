/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file serial.h
 * \brief Tiny cross-platform serial backend for the blhex uploader.
 *
 * One opaque handle, four calls. The implementation is selected at compile
 * time: serial_posix.c (termios) on POSIX, serial_win32.c (DCB) on Windows.
 * Only one of the two .c files compiles to real code; the other guards itself
 * out with the same #ifdef, so the host always links exactly one backend.
 */
#ifndef BLHEX_SERIAL_H
#define BLHEX_SERIAL_H

#include <stddef.h>

/** Opaque port handle (NULL on failure). */
typedef struct serial_port serial_port;

/**
 * Open \p device at \p baud, 8N1, raw mode, with a read timeout.
 * \param device  POSIX tty path ("/dev/ttyUSB0") or Windows port ("COM3").
 * \param baud    Line speed in bits/s (e.g. 115200).
 * \return handle, or NULL on error (errno / GetLastError set by the backend).
 */
serial_port *serial_open(const char *device, int baud);

/** Write exactly \p len bytes. Returns bytes written, or -1 on error. */
long serial_write(serial_port *p, const void *buf, size_t len);

/** Read up to \p len bytes (may return 0 on timeout). Returns count or -1. */
long serial_read(serial_port *p, void *buf, size_t len);

/** Close and free the handle (NULL-safe). */
void serial_close(serial_port *p);

#endif /* BLHEX_SERIAL_H */
