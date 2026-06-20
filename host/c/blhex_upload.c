/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file blhex_upload.c
 * \brief blhex uploader (host, C) — mirrors host/python/blhex_upload.py. Speaks our
 *        Intel-HEX + extension-record protocol. Reuses crc32_ieee from the firmware
 *        CRC library so host and target agree on the image CRC.
 *
 * Modes: --selftest · --dry-run img --addr A [--go] · --port P img --addr A [--go]
 * Serial path is POSIX (termios); Win32 is a TODO.
 */
#include "crc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#endif

static int ihex_line(char *out, unsigned type, unsigned addr, const uint8_t *data, unsigned len)
{
    unsigned sum = len + ((addr >> 8) & 0xFF) + (addr & 0xFF) + type;
    int n = sprintf(out, ":%02X%04X%02X", len & 0xFF, addr & 0xFFFF, type & 0xFF);
    for (unsigned i = 0; i < len; i++) { n += sprintf(out + n, "%02X", data[i]); sum += data[i]; }
    n += sprintf(out + n, "%02X", (unsigned)((-(int)sum) & 0xFF));
    return n;
}

/* Emit the line sequence for an image to a callback. */
typedef void (*line_fn)(const char *line, void *ctx);

static void be32(uint8_t *p, uint32_t v) { p[0]=v>>24; p[1]=v>>16; p[2]=v>>8; p[3]=v; }

static void emit_image(const uint8_t *data, size_t len, uint32_t base, int go,
                       line_fn out, void *ctx)
{
    char ln[300]; uint8_t b[8];
    ihex_line(ln, 0xA0, 0, NULL, 0);                     out(ln, ctx);   /* IDENTIFY */
    be32(b, base); be32(b + 4, (uint32_t)len);
    ihex_line(ln, 0xA1, 0, b, 8);                        out(ln, ctx);   /* ERASE */

    long cur_upper = -1;
    for (size_t off = 0; off < len; ) {
        uint32_t addr = base + (uint32_t)off;
        unsigned upper = (addr >> 16) & 0xFFFF;
        if ((long)upper != cur_upper) {
            uint8_t u[2] = { upper >> 8, upper & 0xFF };
            ihex_line(ln, 0x04, 0, u, 2);                out(ln, ctx);   /* ext-linear */
            cur_upper = upper;
        }
        unsigned n = (len - off < 16) ? (unsigned)(len - off) : 16;
        ihex_line(ln, 0x00, addr & 0xFFFF, data + off, n); out(ln, ctx); /* DATA */
        off += n;
    }
    uint32_t crc = crc32_ieee(data, len);
    be32(b, crc);
    ihex_line(ln, 0xA2, 0, b, 4);                        out(ln, ctx);   /* IMAGE_CRC */
    ihex_line(ln, 0x01, 0, NULL, 0);                     out(ln, ctx);   /* EOF */
    if (go) { be32(b, base); ihex_line(ln, 0xA3, 0, b, 4); out(ln, ctx); } /* GO */
}

static void print_line(const char *line, void *ctx) { (void)ctx; printf("%s\n", line); }

static int selftest(void)
{
    if ((crc32_ieee((const uint8_t *)"123456789", 9)) != 0xCBF43926u) return 1;
    char ln[16]; ihex_line(ln, 0x01, 0, NULL, 0);
    if (strcmp(ln, ":00000001FF") != 0) return 1;
    printf("c selftest: OK (crc32, ihex checksum, EOF)\n");
    return 0;
}

#if !defined(_WIN32)
static void send_serial(const char *line, void *ctx)
{
    int fd = *(int *)ctx;
    char buf[320]; int n = snprintf(buf, sizeof buf, "%s\n", line);
    write(fd, buf, n);
    char r[128]; int k = read(fd, r, sizeof r - 1);
    if (k > 0) { r[k] = 0; printf("%.20s -> %s", line, r); }
}
#endif

int main(int argc, char **argv)
{
    const char *image = NULL, *port = NULL;
    uint32_t addr = 0x2000; int go = 0, dry = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--selftest")) return selftest();
        else if (!strcmp(argv[i], "--dry-run")) dry = 1;
        else if (!strcmp(argv[i], "--go")) go = 1;
        else if (!strcmp(argv[i], "--addr") && i + 1 < argc) addr = strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) port = argv[++i];
        else image = argv[i];
    }
    if (!image) { fprintf(stderr, "usage: blhex_upload [--selftest] img --addr A [--go] [--port P|--dry-run]\n"); return 2; }

    FILE *f = fopen(image, "rb");
    if (!f) { perror("open image"); return 1; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *data = malloc(sz); if (fread(data, 1, sz, f) != (size_t)sz) { return 1; } fclose(f);

    if (dry || !port) { emit_image(data, sz, addr, go, print_line, NULL); free(data); return 0; }

#if !defined(_WIN32)
    int fd = open(port, O_RDWR | O_NOCTTY);
    if (fd < 0) { perror("open port"); free(data); return 1; }
    struct termios t; tcgetattr(fd, &t); cfmakeraw(&t);
    cfsetspeed(&t, B115200); t.c_cc[VTIME] = 20; t.c_cc[VMIN] = 0;
    tcsetattr(fd, TCSANOW, &t);
    emit_image(data, sz, addr, go, send_serial, &fd);
    close(fd);
#else
    fprintf(stderr, "serial on Win32: TODO\n");
#endif
    free(data);
    return 0;
}
