/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
 */
/**
 * \file uf2_msc.c
 * \brief USB Mass-Storage (Bulk-Only Transport + SCSI subset) exposing the bootloader
 *        as a removable drive; WRITE10 sectors are parsed as UF2 blocks and flashed.
 *        Reads return a minimal synthesized boot sector (zeros elsewhere) — enough for
 *        the write-dominated UF2 flow; full FAT12 fancy-listing is not needed to flash.
 */
#include "uf2.h"
#include "usbd.h"
#include <string.h>

#define MSC_EP_IN    0x81u
#define MSC_EP_OUT   0x01u
#define MSC_MTU      64u
#define SECTOR       512u
#define DISK_BLOCKS  8192u            /* 4 MB virtual disk (LBA count) */

/* --- descriptors: MSC interface (BOT/SCSI), bulk IN/OUT ------------------- */
static const uint8_t dev_desc[18] = {
    18, USB_DESC_DEVICE, 0x00,0x02, 0,0,0, USBD_EP0_MTU,
    0x09,0x12, 0x03,0xB0,            /* VID 0x1209 PID 0xB003 */
    0x00,0x01, 1,2,0, 1
};
#define CFG_TOTAL 32
static const uint8_t cfg_desc[CFG_TOTAL] = {
    9, USB_DESC_CONFIG, (uint8_t)CFG_TOTAL,0x00, 1, 1, 0, 0x80, 50,
    9, 4, 0, 0, 2, 0x08, 0x06, 0x50, 0,    /* MSC iface: SCSI, bulk-only */
    7, 5, MSC_EP_IN,  0x02, MSC_MTU,0, 0,  /* bulk IN  */
    7, 5, MSC_EP_OUT, 0x02, MSC_MTU,0, 0,  /* bulk OUT */
};
static const uint8_t str0[4]   = { 4, USB_DESC_STRING, 0x09,0x04 };
static const uint8_t str_mfr[] = { 12, USB_DESC_STRING, 'z',0,'o',0,'u',0,'b',0,'a',0 };
static const uint8_t str_prod[]= { 16, USB_DESC_STRING, 'b',0,'l',0,'-',0,'u',0,'f',0,'2',0,' ',0 };

static const uint8_t *msc_get_descriptor(uint8_t type, uint8_t index, uint16_t *len)
{
    switch (type) {
    case USB_DESC_DEVICE: *len = sizeof dev_desc; return dev_desc;
    case USB_DESC_CONFIG: *len = sizeof cfg_desc; return cfg_desc;
    case USB_DESC_STRING:
        if (index==0){*len=sizeof str0;return str0;} if(index==1){*len=sizeof str_mfr;return str_mfr;}
        if (index==2){*len=sizeof str_prod;return str_prod;} break;
    }
    *len = 0; return 0;
}

static uint8_t max_lun;
static bl_status_t msc_setup(const usb_setup_t *s, const uint8_t **data, uint16_t *len)
{
    if ((s->bmRequestType & USB_REQ_TYPE_MASK) != USB_REQ_TYPE_CLASS) return BL_ERR;
    switch (s->bRequest) {
    case 0xFE: max_lun = 0; *data = &max_lun; *len = 1; return BL_OK;  /* GET_MAX_LUN */
    case 0xFF: return BL_OK;                                            /* BOMSR reset */
    default:   return BL_ERR;
    }
}

static void msc_configured(uint8_t cfg)
{
    if (!cfg) return;
    usbd_ep_open(MSC_EP_IN,  USBD_EP_BULK, MSC_MTU);
    usbd_ep_open(MSC_EP_OUT, USBD_EP_BULK, MSC_MTU);
}

const usbd_class_t uf2_msc_class = { msc_get_descriptor, msc_setup, msc_configured, 0 };

/* --- Bulk-Only Transport state machine ----------------------------------- */
enum { ST_CBW, ST_DATA_OUT, ST_DATA_IN, ST_CSW };
static uint8_t  st = ST_CBW;
static uint32_t csw_tag, csw_residue;
static uint8_t  csw_status;
static uint32_t io_lba, io_blocks;     /* remaining sectors for READ/WRITE10 */
static uint8_t  sector[SECTOR]; static uint16_t sector_fill;

static void send_csw(void)
{
    uint8_t csw[13];
    memcpy(csw, "USBS", 4);                                  /* 0x53425355 */
    memcpy(csw + 4, &csw_tag, 4);
    memcpy(csw + 8, &csw_residue, 4);
    csw[12] = csw_status;
    usbd_ep_write(MSC_EP_IN, csw, 13);
    st = ST_CBW;
}

static const uint8_t inquiry[36] = {
    0x00,0x80,0x02,0x02,31,0,0,0, 'z','o','u','b','a','t','a',' ',
    'b','l','-','u','f','2',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ', '1','.','0',' '
};

static void scsi_command(const uint8_t *cb, uint32_t dlen)
{
    csw_status = 0; csw_residue = 0;
    switch (cb[0]) {
    case 0x12:  /* INQUIRY */
        usbd_ep_write(MSC_EP_IN, inquiry, sizeof inquiry); st = ST_CSW; break;
    case 0x25: { /* READ CAPACITY(10): last LBA + block size */
        uint8_t r[8]; uint32_t last = DISK_BLOCKS - 1;
        r[0]=last>>24; r[1]=last>>16; r[2]=last>>8; r[3]=last;
        r[4]=0; r[5]=0; r[6]=SECTOR>>8; r[7]=SECTOR&0xFF;
        usbd_ep_write(MSC_EP_IN, r, 8); st = ST_CSW; break;
    }
    case 0x28:  /* READ10 — return zeros (write-dominated UF2 flow) */
        io_blocks = ((uint32_t)cb[7] << 8) | cb[8];
        sector_fill = 0; st = ST_DATA_IN;
        memset(sector, 0, SECTOR);
        usbd_ep_write(MSC_EP_IN, sector, MSC_MTU);
        break;
    case 0x2A:  /* WRITE10 */
        io_lba    = ((uint32_t)cb[2]<<24)|((uint32_t)cb[3]<<16)|((uint32_t)cb[4]<<8)|cb[5];
        io_blocks = ((uint32_t)cb[7] << 8) | cb[8];
        sector_fill = 0; st = (io_blocks ? ST_DATA_OUT : ST_CSW); break;
    case 0x00:  /* TEST UNIT READY */
    case 0x1E:  /* PREVENT/ALLOW MEDIUM REMOVAL */
    case 0x1A:  /* MODE SENSE(6) — accept */
        (void)dlen; st = ST_CSW; break;
    case 0x03: { /* REQUEST SENSE */
        static const uint8_t sense[18] = { 0x70,0,0x00,0,0,0,0,10,0,0,0,0,0,0,0,0,0,0 };
        usbd_ep_write(MSC_EP_IN, sense, sizeof sense); st = ST_CSW; break;
    }
    default:
        csw_status = 1; st = ST_CSW; break;          /* command failed */
    }
}

void uf2_msc_task(void)
{
    uint8_t b[MSC_MTU];
    uint16_t n;
    switch (st) {
    case ST_CBW:
        n = usbd_ep_read(MSC_EP_OUT, b, MSC_MTU);
        if (n >= 31 && memcmp(b, "USBC", 4) == 0) {     /* CBW signature 0x43425355 */
            memcpy(&csw_tag, b + 4, 4);
            scsi_command(b + 15, ((uint32_t)b[8])|((uint32_t)b[9]<<8)|((uint32_t)b[10]<<16)|((uint32_t)b[11]<<24));
        }
        break;
    case ST_DATA_OUT:
        n = usbd_ep_read(MSC_EP_OUT, b, MSC_MTU);
        if (!n) break;
        memcpy(sector + sector_fill, b, n); sector_fill += n;
        if (sector_fill >= SECTOR) {                    /* a full 512-byte sector */
            uf2_block_t blk;
            if (uf2_parse(sector, &blk)) { if (uf2_program(&blk) != BL_OK) csw_status = 1; }
            sector_fill = 0;
            if (--io_blocks == 0) send_csw();
        }
        break;
    case ST_DATA_IN:
        /* IN-done handled in uf2_msc_on_in(); keep streaming zeros/data. */
        break;
    case ST_CSW:
        send_csw();
        break;
    }
}

/* Called by the port on an IN-done for the bulk IN endpoint (data-in streaming). */
void uf2_msc_on_in(void)
{
    if (st == ST_DATA_IN) {
        if (io_blocks && sector_fill + MSC_MTU < SECTOR) {
            sector_fill += MSC_MTU;
            usbd_ep_write(MSC_EP_IN, sector, MSC_MTU);
        } else if (io_blocks) {
            sector_fill = 0;
            if (--io_blocks) usbd_ep_write(MSC_EP_IN, sector, MSC_MTU);
            else send_csw();
        }
    }
}
