/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file samba.c
 * \brief SAM-BA monitor subset (arduino-like) — V/N/W/w/O/o/H/h/G over a byte
 *        transport. Flash-region writes are routed through the image manager;
 *        'G' jumps to the application via the HAL.
 *
 * First-iteration subset: enough to identify, write and jump. Binary S/R bulk
 * transfer is a later refinement (see todo.md).
 */
#include "samba.h"
#include "hal.h"

static void emit_str(samba_t *s, const char *p) { while (*p) s->emit((uint8_t)*p++); }

static void emit_hex32(samba_t *s, uint32_t v)
{
    static const char hx[] = "0123456789ABCDEF";
    s->emit('0'); s->emit('x');
    for (int i = 28; i >= 0; i -= 4) s->emit((uint8_t)hx[(v >> i) & 0xF]);
    emit_str(s, "\n\r");
}

/* Parse a hex field starting at *pp, advance past it; returns the value. */
static uint32_t parse_hex(const char **pp)
{
    uint32_t v = 0; const char *p = *pp;
    while (*p == ',' || *p == ' ') p++;
    while (1) {
        char c = *p;
        uint32_t d;
        if (c >= '0' && c <= '9') d = (uint32_t)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (uint32_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (uint32_t)(c - 'A' + 10);
        else break;
        v = (v << 4) | d; p++;
    }
    *pp = p;
    return v;
}

static void mem_write(samba_t *s, uint32_t addr, uint32_t val, uint8_t width)
{
    const hal_memmap_t *mm = hal_memmap();
    if (addr >= mm->app_base && addr < mm->flash_base + mm->flash_size) {
        uint8_t bytes[4] = { (uint8_t)val, (uint8_t)(val >> 8),
                             (uint8_t)(val >> 16), (uint8_t)(val >> 24) };
        if (bl_image_seek(s->img, addr) == BL_OK)
            bl_image_write(s->img, bytes, width);
    } else {
        volatile uint8_t *p = (volatile uint8_t *)(uintptr_t)addr;
        for (uint8_t i = 0; i < width; i++) p[i] = (uint8_t)(val >> (8 * i));
    }
}

static void process(samba_t *s)
{
    const char *p = s->line;
    char cmd = *p++;
    switch (cmd) {
    case 'V': emit_str(s, "BL-samba v1 (zoubata)\n\r"); break;
    case 'N': s->binary_mode = true; emit_str(s, "\n\r"); break;
    case 'W': { uint32_t a = parse_hex(&p), v = parse_hex(&p); mem_write(s, a, v, 4); } break;
    case 'H': { uint32_t a = parse_hex(&p), v = parse_hex(&p); mem_write(s, a, v, 2); } break;
    case 'O': { uint32_t a = parse_hex(&p), v = parse_hex(&p); mem_write(s, a, v, 1); } break;
    case 'w': { uint32_t a = parse_hex(&p); emit_hex32(s, *(volatile uint32_t *)(uintptr_t)a); } break;
    case 'h': { uint32_t a = parse_hex(&p); emit_hex32(s, *(volatile uint16_t *)(uintptr_t)a); } break;
    case 'o': { uint32_t a = parse_hex(&p); emit_hex32(s, *(volatile uint8_t  *)(uintptr_t)a); } break;
    case 'G': { uint32_t a = parse_hex(&p);
                bl_image_end(s->img);
                hal_jump_to_app(a ? a : hal_memmap()->app_base); } break;
    default: break;
    }
}

void samba_init(samba_t *s, samba_emit_fn emit, bl_image_t *img)
{
    s->emit = emit; s->img = img; s->binary_mode = false;
    s->addr = 0; s->arg = 0; s->state = 0; s->pos = 0;
}

bl_status_t samba_feed(samba_t *s, uint8_t byte)
{
    if (byte == '#' || byte == '\n' || byte == '\r') {
        if (s->pos) { s->line[s->pos] = '\0'; process(s); s->pos = 0; }
        return BL_OK;
    }
    if (s->pos < sizeof(s->line) - 1) s->line[s->pos++] = (char)byte;
    return BL_OK;
}
