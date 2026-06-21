/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file serial_posix.c
 * \brief POSIX (termios) serial backend. Compiles to real code everywhere
 *        except Windows, where serial_win32.c takes over (mutually exclusive
 *        via the same #ifdef).
 */
#include "serial.h"

#if !defined(_WIN32)

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

struct serial_port { int fd; };

/* Map a numeric baud to a termios Bxxx constant (common rates). */
static speed_t baud_const(int baud)
{
    switch (baud) {
        case 9600:   return B9600;
        case 19200:  return B19200;
        case 38400:  return B38400;
        case 57600:  return B57600;
        case 115200: return B115200;
        case 230400: return B230400;
        default:     return B115200;
    }
}

serial_port *serial_open(const char *device, int baud)
{
    int fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0)
        return NULL;
    /* Back to blocking I/O; VMIN/VTIME drive the read timeout below. */
    fcntl(fd, F_SETFL, 0);

    struct termios t;
    if (tcgetattr(fd, &t) != 0) {
        int e = errno; close(fd); errno = e; return NULL;
    }
    cfmakeraw(&t);                 /* 8N1, no flow control, no echo/canon */
    speed_t s = baud_const(baud);
    cfsetispeed(&t, s);
    cfsetospeed(&t, s);
    t.c_cflag |= (CLOCAL | CREAD); /* ignore modem lines, enable receiver */
    t.c_cc[VMIN]  = 0;             /* non-blocking-ish: return on timeout   */
    t.c_cc[VTIME] = 20;            /* 2.0 s inter-byte read timeout         */
    if (tcsetattr(fd, TCSANOW, &t) != 0) {
        int e = errno; close(fd); errno = e; return NULL;
    }
    tcflush(fd, TCIOFLUSH);

    serial_port *p = (serial_port *)malloc(sizeof *p);
    if (!p) { close(fd); errno = ENOMEM; return NULL; }
    p->fd = fd;
    return p;
}

long serial_write(serial_port *p, const void *buf, size_t len)
{
    if (!p) return -1;
    const char *b = (const char *)buf;
    size_t done = 0;
    while (done < len) {
        ssize_t n = write(p->fd, b + done, len - done);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        done += (size_t)n;
    }
    return (long)done;
}

long serial_read(serial_port *p, void *buf, size_t len)
{
    if (!p) return -1;
    for (;;) {
        ssize_t n = read(p->fd, buf, len);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        return (long)n;   /* 0 == timeout (VMIN=0, VTIME elapsed) */
    }
}

void serial_close(serial_port *p)
{
    if (!p) return;
    close(p->fd);
    free(p);
}

#endif /* !_WIN32 */
