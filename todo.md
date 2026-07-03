# TODO — derived from spec.md

> Implementation plan & task list. Legend: [ ] todo · [~] in progress · [x] done
> Last reorganized 2026-06-20; status refresh 2026-07-03 (broad-MCU pipeline integrated:
> PIC16/18/24 + dsPIC33F/E/CK + PIC32MM + PIC32CM families; SAM-BA bulk S/R; CAN-FD; USB
> on SAM/SAME5x/SAML21/SAM3X/PIC32MM; CMake + autoconf autodetection — **177 targets**).
> See `spec.md` for design, `ask.md` for decisions.

---

## ✅ DONE

### Setup & architecture
- [x] Repo structure (3 layers): `src/<cpu>/driver/<ip>`, `src/library/<proto>`, `src/app/<perso>`, `include`, `linker`, `config`, `build`
- [x] Toolchains confirmed: arm-none-eabi-gcc, avr-gcc, host gcc, make, openocd (see `toolchains.md`)
- [x] Makefile with `TARGET=` selection + per-target `config/targets/<name>.mk`
- [x] Build profiles: release (`-Os`) / debug+verbose (`DEBUG=1`)
- [x] git repo, author zoubata, commit-on-milestone policy (#35)

### Common APIs (.h) — directive #18
- [x] `include/{bl_types,hal,transport(+autoprobe),bl_protocol,bl_app}.h`
- [x] Library APIs: `crc.h`, `hexparse.h`, `stk500.h`, `samba.h`, `xmodem.h`
- [x] Driver APIs (SAMD2x): `nvmctrl_U2207`, `sercom_U2201`, `port_U2210`, `gclk_U2102`

### First port — ATSAMD20J18 (Cortex-M0+) — COMPILE-OK + TESTS-OK
- [x] Drivers: gclk/port/nvmctrl/sercom(USART); startup; hal (jump-to-app)
- [x] Core: transport, image manager (bl_protocol), CRC-16/32
- [x] Personality `arduino` = SAM-BA monitor subset over USART
- [x] 3 linker scripts: bootzone / boot2nd / app (#32); config; Makefile
- [x] Build: text 3032 B, `.hex`/`.bin` (commit f74f987)
- [x] Host unit tests (mock HAL): 14/14 pass (commit 2ee13e1)

---

## 🔧 IN PROGRESS / NEXT

### Agent pipeline — broad MCU coverage (Pierre 2026-06-28; INTEGRATED 2026-07-03)
Each item = one sub-agent that reuses/extends an existing port. Integrated to master
in slices (one commit/family); the XC families are wired into `scripts/build_xc.sh`
and `scripts/gen_supported_mcus.sh`. `docs/supported-mcus.md` = **177 buildable targets**.

- [x] **PIC18 K40/K42/Q10/Q43** (NVMCON-engine generalization of `src/pic18`) — commit `a313d26`
- [x] **0. integrate + commit** the PIC16F-7-families + PIC18 K-series (12 slices, `b318d11`..`1a7f050`)
- [x] **0b. update the .md** — regen `docs/supported-mcus.md` (177 targets, sizes via xc*-objdump)
- [x] **1. PIC16F big list (~65)** — `src/pic16` reuse + extended `pic16f1_regs.h` (commit `60bd0af`)
- [x] **2. PIC32MX 1xx/2xx + PIC32CM** — `deccfc5` (MX 1xx/2xx) + `1a7f050` (PIC32CM 1216LS/2532JH/5164LE + bootzone linkers)
- [x] **3. PIC18 high-pin** — K22/K80/K90 (PIC18F65/66/67xx), J10/J50, legacy 65xx/8xxx via new `pic18_regs.h`/`pic18_modern_regs.h` (commit `a313d26`)
- [x] **4. dsPIC33F/E/CK** — new `src/dspic33f` (`ff56ec0`), `src/dspic33e` (`12c104c`), `src/dspic33ck` (`14e232b`)
- [x] **5. PIC32MM** — new microMIPS `src/pic32mm` GPM/GPL (commit `ce4f6b0`). PIC32MZ already covered; PIC32MX 3xx-7xx reuse `src/pic32mx` — [ ] not yet added.
- [x] **6. PIC24F/H/E** — new `src/pic24` FJ GA/GB/DA, HJ GP, EP GP (XC16, commit `4f4fe12`)
- [~] **7. PIC16 TQFP-64** — 1938/1939, 1946/1947, 18875/76/77, 1919x registered in `mcu.h`/big list; dedicated APFCON-not-PPS handling for 193x/194x still to verify on the sweep.
- [ ] **PIC32MX 3xx-7xx** F0xx-F512 (reuse `src/pic32mx`); **PIC18F46K50** (no DFP in installed XC8); **pic32mz1025w104132** (blocked by vendor PIC32MZ-W_DFP banner defect — config.h fixed, waits on Microchip)

### Build system / toolchain autodetection (Pierre 2026-06-28; DONE 2026-07-03)
- [x] **CMake** auto-detection layer — `CMakeLists.txt` + `docs/cmake-autodetect.md`
      (commit `a5a52bb`). Detects all 9 suites (arm/avr/riscv/avr32/xtensa/xc8/16/32/dsc),
      drives the existing `make TARGET=` flow reusing per-target `.mk` metadata, passes a
      `CROSS=` override for off-PATH suites, `bl_report` target prints the summary, skips
      absent suites. Verified building 4 representative targets.
- [x] **GNU autoconf** variant — `configure.ac` + `m4/bl_detect.m4` + `config.mk.in` +
      `Makefile.detected.in` + `docs/autoconf-detect.md` (commit `c07fdfc`). Mirrors the
      CMake detection; `./configure` emits `config.mk` + `Makefile.detected`; generated
      outputs gitignored. Verified: `autoreconf -i` → `./configure` (9 suites) → builds
      atsamd21g18a (on-PATH) + atmega328p (off-PATH avr `CROSS=`).
- [ ] Optional follow-up: drive the Microchip XC ports through CMake/autoconf too (today
      they stay on `scripts/build_xc_*.sh` — GCC-incompatible CLIs — and are report-only).
- [~] **`./install/`** — single directory gathering, as symlinks, BOTH the toolchain
      **installer archives** (in the VirtualBox share `/shared/`: arm-gnu, avr8 ×2,
      `MPLABX-v6.30`, `xc32-v5.10`, xc8 ×2, xc-dsc ×2, crosstool-source — ~3.5 GB) AND the
      already-**installed** suite roots (`/opt/{arm,avr8,microchip}`, `$HOME` arm-gnu/avr8/
      avr32/.espressif/esp-idf, `/usr`). Built by `scripts/link_toolchains.sh` (idempotent).
      Feeds the autodetection above + a reproducible reinstall. Symlinks are machine-specific
      → gitignored; the script + `install/README.md` inventory are tracked.

### Finish the SAMD20 slice
- [x] SAM-BA **binary S/R** bulk transfer (real upload), not just word writes — commit
      `913552f`: `S<addr>,<len>#`+raw stream to the flash image / `R<addr>,<len>#` raw read;
      host test `test_samba.c` (5 checks incl. a page-crossing 80 B transfer).
- [ ] Build BL in **app area** (boot2nd) + a **basic UART test app** `test/app_uart/` (#36)
- [ ] On-target system test on real Arduino HW (Pierre connects later) → `test.md`
- [ ] Release-like optimized build sanity (no verbose/debug) — workflow step 9

---

## 📋 BACKLOG

### Transports (driver layer) — directive #6
- [x] USART (SERCOM) + **I2C target** (SERCOM) behind one `transport_drv_t`; selectable
      via `TRANSPORT=usart|i2c` (`src/core/app_transport.c`). Same personality runs on
      either → TAL abstraction validated (HW test pending). Foundation for gateway (#52).
- [x] **SPI target** (SERCOM) added — `TRANSPORT=spi` (2984 B). USART/I2C/SPI all from
      one IP behind one `transport_drv_t`. (HW test pending.)
- [x] **CAN (Bosch M_CAN)** on SAMC21 — `make TARGET=atsamc21g18a TRANSPORT=can` binds
      `mcan_samc21_can` behind one `transport_drv_t` (`src/samc21/driver/can/`). Classic
      CAN 2.0, 11-bit IDs, 1 TX buffer + RX FIFO0 (accept-all), bytes coalesced into
      ≤8-byte frames (flush on fill/flush()). blhex+CAN builds 3396 B; driver .text 734 B.
      Bit timing hardcoded 500 k @ 8 MHz CAN clock; on-bus HW validation pending (TODO).
- [x] **LIN (UART-based)** on SAMC21 — `make TARGET=atsamc21g18a TRANSPORT=lin` binds
      `lin_samc21_lin` (`src/samc21/driver/lin/`). LIN-master via SERCOM USART FORM=LIN
      master + hardware LINCMD break/sync/PID header per frame burst; bytes carried as the
      LIN response stream. blhex+LIN builds 3692 B; driver .text 470 B. Classic checksum
      not inserted (protocol carries its own CRC); on-bus LIN-slave interop pending (TODO).
- [x] USB device stack (CDC/MSC/HID/DFU) — done, see Personalities below.
- [x] **CAN-FD** — `TRANSPORT=canfd` on the shared SAMC21 M_CAN driver (commit `8b636a5`):
      `CCCR.FDOE`+`BRSE`, data-phase `DBTP`, `TXESC`/`RXESC` 64-byte code, FDF+BRS TX header,
      FD DLC↔length table. blhex+canfd 3504 B; classic CAN unregressed. On-bus HW validation
      pending (like classic CAN/LIN).
- [ ] Autoprobe across candidate pin-mux sets (Q3); multi-protocol on multiple pins (Q8)
- [ ] `config/transports/*.h` defaults; per-target `config.h` protocol+pin list

### Personalities (application layer) — directives #10/#11/#12/#13/#30
- [x] **`stk500`** (STK500v2 / AVR068, `avrdude -c stk500v2`-compatible) — byte-fed
      message engine (`src/library/stk500/stk500.c`): SIGN_ON, GET/SET_PARAMETER,
      LOAD_ADDRESS, ENTER/LEAVE_PROGMODE, CHIP_ERASE, PROGRAM/READ_FLASH_ISP, SPI_MULTI;
      delegates flash to the image manager. Personality `src/app/stk500/`, `APP=stk500`
      (wired on atmega328p, builds 3114 B). Host-tested 17/17 (`test/host/test_stk500.c`).
      [ ] stk600 variant; wire APP=stk500 on more targets.
- [x] **USB device stack (MCU-independent)** — `src/library/usb/`: chapter-9
      enumeration core (`usb_device.c`) on the `usbd.h` controller contract, **CDC-ACM**
      class (`cdc_acm.c`, virtual serial → `transport_drv_t`, runs samba/stk500/blhex
      over USB) and **DFU 1.1** class (`dfu.c`, `dfu-util -D` flashing via the image
      manager), **UF2** (`uf2.c`+`uf2_msc.c`, USB-MSC drag-and-drop; `usb-uf2`, 4008 B,
      host 8/8) and **HID** (`hid.c`, firmware via HID Output reports; `usb-hid`, 2752 B,
      host 78/78). DFU also does UPLOAD (`dfu-util -U`) + manifestation + DETACH (22/22).
      Host-tested: test_usb 12 + test_cdc 10 + test_dfu 22 + test_uf2_msc 8 + test_hid 78.
      Built on SAMD21 via `src/samd21/driver/usb/driver_usb_samd21.c`. Apps: usb-dfu,
      usb-uf2, usb-hid (all build on atsamd21g18a).
- [~] per-MCU USB controller drivers beyond SAMD21 — **4 distinct IPs now covered:**
      - [x] **SAM USB** generalized — `driver_usb_sam.c` serves SAMD21 + 5×SAME5x + SAML21
            (7 targets, per-family clock/mux/pad-cal; commits `25c5917`+`0e6f366`).
      - [x] **SAM3X8E UOTGHS** (Arduino Due) — `driver_usb_sam3x.c`, usb-dfu/uf2/hid (`3b329c6`).
      - [x] **Microchip FS USB (BDT)** on PIC32MM — `driver_usb_pic32mm.c` (commit `3639308`),
            the shared module of PIC18-USB / PIC24-GB / PIC32MX-2xx (EVEN-BD single-buffered;
            48 MHz USB clock via DEVCFG2 fuses — HW-validation TODO).
      - [ ] remaining, feasible (have USB regs): SAMV71 USBHS, Kinetis MK64/66 USBOTG,
            STM32F405 USB-OTG-FS, AVR-DU/AT90USB; extend the BDT driver to PIC18F*5K50 /
            PIC24FJ-GB / PIC32MX250.
      - [ ] blocked here (stub headers carry no USB registers): nRF52840, STM32F1/G4,
            RP2040, RA4M1, GD32, CH32 — need per-chip register-map authoring from datasheets.
- [x] **`xmodem`** — XMODEM/CRC-16 receive engine over the transport contract; personality
      `src/app/xmodem/` (`APP=xmodem`, SAMD21 USART, 3048 B). Host-tested 8/8.
- [x] **`mcuboot`** — MCUboot image verification (header magic 0x96f3b83d + SHA-256 TLV,
      compact embedded SHA-256) = verified boot; `APP=mcuboot` (SAMD21, 2420 B). Host 10/10.
      Integrity only (asymmetric signature TLVs not checked). [ ] SMP/serial-recovery upload.
- [x] CAN/serial personalities all done (ref openblt): **`uds`** (ISO-TP ISO 15765-2 +
      UDS ISO 14229: 0x10/11/27/34/36/37/3E, real NRCs; `APP=uds TRANSPORT=can` on SAMC21,
      3936 B; host ISO-TP 27/27 + UDS 25/25), **`canopen`** (CiA 302 SDO download 0x1F50/1,
      SAMC21 CAN, 3008 B, 25/25), **`modbus`** (RTU slave FC 0x10/06/03, SAMD21, 3256 B,
      30/30), **`xcp`** (slave PGM sequence, SAMD21, 3100 B, 34/34).
- [x] **`blhex`** lib — Intel-HEX base + ext records (IDENTIFY/ERASE/IMAGE_CRC/GO),
      whole-image CRC-32 (`src/library/blhex/` + `hexparse`), host-tested 7/7 (#30)
- [x] `blhex` as a selectable app personality (`src/app/blhex/`); `make APP=blhex` builds
      on SAMD20 (3596 B). App selection via `APP=arduino|blhex` (bl_main moved to core).
- [x] **`gateway`** personality (directive #52): relays bytes between two simultaneous
      transports (USART host ↔ I2C downstream on a 2nd SERCOM); `make APP=gateway` on
      SAMD20 (2388 B). Shows multiple transports live at once (Q6/Q8). HW test pending.
- [ ] gateway: make source/dest + pins fully config-driven; add USB/SPI endpoints;
      instance-based drivers (current transport drivers are singletons) for same-type bridges
- [ ] (later) AVR109, STM32 AN3155, NXP kboot, J1939

### Target ports — 9 ISAs / 9 toolchain suites, 177 buildable targets
> Count is `docs/supported-mcus.md` (auto-generated 2026-07-03). ISAs: ARM Cortex-M, AVR
> 8-bit, AVR32, PIC 8-bit (PIC16/PIC18), PIC 16-bit (PIC24/dsPIC33), MIPS32 (PIC32M),
> RISC-V RV32, Xtensa. The entries below narrate the representative/first port of each
> family; per-part sizes live in `docs/supported-mcus.md`.
**ARM Cortex-M:**
- [x] **SAMD21G18A** — builds (reuses SAMD20 gclk/port/nvmctrl/startup/hal; only SERCOM
      versioned per-CPU via `mcu.h`). Cross-CPU driver reuse proven.
- [x] **SAM3X8E (Arduino Due, Cortex-M3)** — 3rd ARM core (M0+→M3) with entirely
      different peripherals (UART/EEFC/PIO/PMC vs SERCOM/NVMCTRL/PORT/GCLK); same
      hal/transport contracts + shared core. Builds 2516 B.
- [x] **SAMV71Q21B (Microchip, Cortex-M7)** — highest Cortex-M tier (M0+→M3→M4→M4F→**M7**,
      ARMv7E-M). REUSES the SAM3X M3/M4 startup verbatim (ARMv7-M vectors + VTOR) and the
      same SAM-style EEFC/UART/PIO/PMC IP (driver logic identical; only single EEFC vs
      dual, 512 B page, and PIO mux via ABCDSR[0/1] vs ABSR). **Flash @ 0x00400000** (not
      0x0!), SRAM 384 KB @ 0x20400000. M7 caches/TCM left disabled (no maintenance needed
      for a BL); FPU soft-float. Cortex-M7 core from `cmsis/core5` (core_cm7.h). Hand-written
      minimal device header (vendor CMSIS pack unreachable on build host). Builds 2604 B
      (blhex) / 2196 B (arduino), 0 warnings.
- [x] **SAMC21G18A** (M0+, CAN, 5V) — reuses SAMD port/nvmctrl/startup; SAMC21-specific
      clock (OSC48M/MCLK/PCHCTRL) + SERCOM. Builds 3572 B (USART) / 3396 B (CAN) /
      3692 B (LIN). First target with **CAN (M_CAN)** and **LIN** transports (above).
- [x] **STM32F405RG (STMicroelectronics, M4)** — vendor independence; FPEC flash, USART2,
      reuses M3/M4 startup. Builds 2800 B. (STM32F407 = same family, needs its part header.)
- [x] **STM32F103C8 ("blue pill", STMicroelectronics, M3)** — 2nd ST FAMILY (F1, Cortex-M3
      vs the F4's M4); same vendor, DIFFERENT flash IP. The **F1 FPEC** erases by **1 KB page**
      (page address written to `FLASH->AR`, PER+STRT) and programs by **half-word (16 bit)**,
      unlike the F4 sector/PSIZE word FPEC — but shares the same KEYR unlock (0x45670123 /
      0xCDEF89AB). Polled **USART1** on PA9 (TX, AF push-pull)/PA10 (RX) via the F1 CRL/CRH
      config nibbles (no AFR), PCLK2 = HSI 8 MHz at reset. Reuses the M3/M4 startup
      (`startup_sam3x.c`) + Cortex-M3 CMSIS core (`cmsis/core`, not core5) + VTOR jump.
      MINIMAL hand-written device header (`src/stm32f1/regs/stm32f103_regs.h`, RM0008;
      ST CMSIS F1 pack absent on host). 64 KB flash @0x08000000, 20 KB RAM @0x20000000,
      8 KB bootloader region. Builds 2588 B (blhex) / 2108 B (arduino), 0 warnings.
- [x] **STM32G431 (Nucleo-G431, STMicroelectronics, M4F)** — 3rd ST FAMILY (G4), after the
      F4 (M4) and F1 (M3); same vendor, a THIRD distinct flash IP. The **G4 FPEC** erases by
      **2 KB page** selected by NUMBER in `FLASH->CR.PNB` (bits 3:10, +PER+STRT) and programs
      by **double-word (64 bit = two consecutive 32-bit stores)** with `CR.PG`, polling
      `SR.BSY`/`SR.EOP` — unlike the F1 (1 KB page, FLASH->AR, half-word) and F4 (sector/PSIZE,
      word); shares the same KEYR unlock (0x45670123 / 0xCDEF89AB) but at the G4 register
      offsets. Recent **USART2** IP (F0/G0-style: ISR/RDR/TDR, not SR/DR) on PA2 (TX, AF7)/PA3
      (RX) via MODER+AFRL, PCLK1 = HSI16 16 MHz at reset. Reuses the M3/M4 startup
      (`startup_sam3x.c`) + Cortex-M4 CMSIS core (`cmsis/core5`) + VTOR jump; built soft-float
      (-mcpu=cortex-m4, no -mfpu — the polled bootloader needs no FPU). MINIMAL hand-written
      device header (`src/stm32g4/regs/stm32g431_regs.h`, RM0440; ST CMSIS G4 pack absent on
      host). 128 KB flash @0x08000000, 32 KB RAM @0x20000000, 8 KB bootloader region. LED on
      PA5 (Nucleo-G431 LD2). Builds 2724 B (blhex) / 2216 B (arduino), 0 warnings.
- [x] **nRF52840 (Nordic Semiconductor, M4F)** — 5th ARM VENDOR (after Atmel/Microchip,
      ST, NXP, Raspberry Pi). 1 MB internal flash @0x00000000 self-programmed through the
      very simple **NVMC** (CONFIG=WEN → store 32-bit words into mapped flash, poll READY;
      CONFIG=EEN + ERASEPAGE for a 4 KB page). Legacy polled **UART0** (NRF_UART0, not the
      UARTE/DMA block): flexible PSEL pin mux, Nordic-encoded BAUDRATE (115200=0x01D7E000),
      STARTTX/STARTRX tasks + TXDRDY/RXDRDY events. LED on P0.13 (DK LED1, active-low). Own
      M4F startup (ARMv7-M vectors + VTOR). MINIMAL hand-written device header
      (`src/nrf52840/regs/nrf52840_regs.h`, Nordic MDK absent on host). Builds 2676 B
      (blhex) / 2204 B (arduino), warning-free.
- [x] **EFM32GG990F1024 (Silicon Labs / Energy Micro "Giant Gecko", M3)** — NEW ARM VENDOR
      (Silicon Labs joins Atmel/Microchip, ST, NXP, Raspberry Pi, Nordic). 1 MB internal
      flash @0x00000000 self-programmed through the **MSC**: unlock `LOCK=0x1B71`, set
      `WRITECTRL.WREN`, load `ADDRB`+`WRITECMD.LADDRIM`, then 4 KB page erase
      (`WRITECMD.ERASEPAGE`) or 32-bit word program (`WDATA`+`WRITECMD.WRITEONCE`,
      auto-increment), polling `STATUS.BUSY`/`WDATAREADY`. USART-class polled **UART0**
      (CMD/CTRL/FRAME/CLKDIV/STATUS TXBL/RXDATAV, fractional 16x baud divider), pins via
      **ROUTE** location 1 (TX=PE0/RX=PE1); peripheral clocks gated through **CMU**
      HFPERCLKEN0 (GPIO+UART0); reset clock = HFRCO 14 MHz. LED on PE2 (STK3700). Reuses the
      SAM3X Cortex-M3 startup verbatim (ARMv7-M vectors + VTOR) and `cmsis/core` core_cm3.h.
      MINIMAL hand-written device header (`src/efm32gg/regs/efm32gg_regs.h`, Silicon Labs
      CMSIS pack absent on host). Builds 2636 B (blhex) / 2148 B (arduino), warning-free.
- [x] **TM4C123GH6PM (Texas Instruments Tiva C, M4F)** — NEW ARM VENDOR (Texas Instruments
      joins Atmel/Microchip, ST, NXP, Raspberry Pi, Nordic, Silicon Labs). 256 KB internal
      flash @0x00000000 self-programmed through the **TI flash controller**: load `FMA`
      (target address) + `FMD` (32-bit word), then `FMC = WRKEY(0xA442) | WRITE` to program
      a word, or `FMC = WRKEY | ERASE` (FMA = page base) to erase a **1 KB page**; the
      WRITE/ERASE bit self-clears when the operation completes (no unlock sequence — the key
      gates each command). PL011-like polled **UART0** on PA0(RX)/PA1(TX): TXFF/RXFE flags in
      UARTFR, IBRD/FBRD baud divider off the 16 MHz PIOSC (UARTCC=PIOSC), 8N1; pins routed via
      GPIO PORTA AFSEL+PCTL+DEN. Peripheral clocks gated through **SYSCTL** RCGCUART(UART0) +
      RCGCGPIO(PORTA/PORTF), read-back via PRUART/PRGPIO. Reset clock = PIOSC 16 MHz. LED on
      PORTF PF1 (Launchpad RGB red, active-high). Own M4F startup (ARMv7-M vectors + VTOR),
      `cmsis/core5` core_cm4.h. MINIMAL hand-written device header
      (`src/tm4c123/regs/tm4c123_regs.h`, TI TivaWare absent on host). Builds 2712 B (blhex) /
      2252 B (arduino), warning-free.
- [x] **RA4M1 / R7FA4M1AB (Renesas RA, M4F)** — NEW ARM VENDOR (Renesas joins Atmel/Microchip,
      ST, NXP, Raspberry Pi, Nordic, Silicon Labs, Texas Instruments → 9th vendor). This is the
      MCU of the **Arduino UNO R4** (Minima/WiFi). 256 KB code flash @0x00000000 self-programmed
      through the **FACI/FCU** (Flash Application Command Interface) — the most complex flash IP
      in the tree: `FENTRYR = 0xAA01` enters code-flash P/E mode, block erase issues FACI `0x20`
      + `FSADDR`/`FEADDR` + `0xD0` confirm (**2 KB block**), program issues `0xE8` + half-word
      count + the data half-words + `0xD0` confirm (**8-byte line**), each polled on
      `FSTATR.FRDY` and checked for ILGLERR/ERSERR/PRGERR, then `FENTRYR = 0xAA00` returns to
      read mode. ⚠️ The exact FACI command byte stream is a **PLAUSIBLE, documented
      reconstruction** (TODO HW: validate against the RA4M1 flash chapter / Renesas FSP
      `r_flash_lp` on real silicon); the code compiles and links cleanly and follows the FACI
      state machine. Polled **SCI2** async UART on P301(RXD)/P302(TXD): SSR TDRE/RDRF flags,
      BRR = PCLKB/(32*baud)-1 off the 8 MHz MOCO reset clock, 8N1; SCI2 ungated via
      **MSTPCRB** (unlock through PRCR=0xA50B), pins muxed through **PFS** (PMR + PSEL=SCI).
      LED on **P102** (Arduino UNO R4 D13) driven via the PmnPFS PDR/PODR bits. Renesas
      **Option-Setting Memory** (OFS0/OFS1 @0x400, ID code @0x408) emitted by the startup as
      all-ones = erased default → IWDT/WDT auto-start OFF; the linker pins the `.ofs` section at
      flash 0x400. Own M4F startup (ARMv7-M vectors + VTOR), `cmsis/core5` core_cm4.h. MINIMAL
      hand-written device header (`src/ra4m1/regs/ra4m1_regs.h`, Renesas FSP absent on host).
      Builds 3840 B (blhex) / 3336 B (arduino) — figure includes the ~1 KB vector→OFS gap pinned
      at 0x400; pure code ≈ 2.8 KB / 2.3 KB — warning-free.
- [x] **SAME51J20A (M4F)** — 6th ARM family / 4th ARM core (M0+→M3→M4→M4F). SERCOM
      family like SAMC21 (GCLK PCHCTRL/MCLK, 48 MHz DFLL reset clock) but a DIFFERENT
      flash IP: **NVMCTRL U2409** (8 KB block erase, 512 B page, command in CTRLB, byte
      ADDR). Reuses SAMD PORT + shared SERCOM transport + M3/M4 startup. SERCOM APB
      clocks split across APBA/APBB/APBD. 1 MB flash / 256 KB RAM. Builds 3780 B.
- [x] **SAME54P20A (M4F)** — NEAR-CLONE of the SAME51: SAME flash IP (NVMCTRL U2409),
      SAME PORT (U2210), SAME GCLK PCHCTRL/MCLK, SAME 48 MHz DFLL reset clock. REUSES the
      SAME51 nvmctrl + clock drivers VERBATIM, the M3/M4 startup, the SAMD PORT driver and
      SAMD app_transport binding. Only differences: 8 SERCOM instances (vs 6 on the
      J-package) — a SAME54 SERCOM table (0..7, SERCOM4..7 on APBD) — and more pins.
      Vendored Apache-2.0 Atmel/Microchip SAME54P20A CMSIS headers. 1 MB / 256 KB.
      Builds 3808 B (blhex) / 3356 B (arduino), warning-free.
- [x] **SAML21J18B (M0+, low-power)** — Atmel low-power family. REUSES the SAMD
      NVMCTRL U2207 + PORT U2210 drivers + SAMD startup + shared SERCOM transport
      verbatim; only the clock differs (OSC16M @ 16 MHz, GCLK PCHCTRL/MCLK) and the
      SERCOM APB enable is per-instance (SERCOM0..4 APBC, SERCOM5 APBD). 256 KB /
      32 KB. Builds 3596 B.
- [x] **SAME53J18A / J19A / J20A (M4F)** — EXACT sibling of the SAME51 (pin-compat
      group **64p-4**: SAMD51J/SAML22J TQFP64). Same SERCOM0..5, same NVMCTRL U2409,
      same PORT U2210, same GCLK PCHCTRL/MCLK, same 48 MHz DFLL reset clock; the
      families differ only in peripherals the BL never uses (SAME51 CAN0/CAN1 ↔ SAME53
      GMAC/SDHC1). REUSES the SAME51 clock + U2409 NVMCTRL + SERCOM drivers and the
      SAMD PORT driver VERBATIM, the M3/M4 startup, and the SAMD app_transport binding.
      The vendored SAME53 CMSIS device headers re-include the register-identical SAME51
      headers (`-Isrc/same51/cmsis`); flash size from CMSIS `FLASH_SIZE` (256 KB / 512 KB
      / 1 MB; RAM 128 / 192 / 256 KB). 3 configs. Builds 3780 B (blhex) / 3328 B
      (arduino), warning-free.
- [x] **SAML22J16A / J17A / J18A (M0+, low-power SLCD)** — segment-LCD low-power cousin
      of the SAML21 (same pin-compat group **64p-4**). Same IP versions: NVMCTRL U2207
      (256 B row / 64 B page), PORT U2210, SERCOM U2201, OSC16M @ 16 MHz, GCLK PCHCTRL/
      MCLK — register **field layouts bit-identical** to the SAML21. REUSES the SAMD
      U2207 NVMCTRL + U2210 PORT drivers and the SAMD startup VERBATIM. The only
      Microchip-distributed SAML22 CMSIS is the modern *flat* style (incompatible with
      the union-style SAMD/SAML21 drivers) and no union saml22 exists in cmsis-header-sam,
      so the vendored SAML22 CMSIS **reuses the SAML21 union register-field headers**
      (`-Isrc/saml21/cmsis`) and carries only the SAML22 base-address map + GCLK IDs.
      Divergences handled explicitly: J-package has **only SERCOM0..3** (own 4-entry
      table) and SERCOM sits at **APBC bit 1+** (EVSYS takes bit 0 — the SAML21 macro
      starts SERCOM0 at bit 0, so the mask is computed by hand). Flash from CMSIS
      `FLASH_SIZE` (64 / 128 / 256 KB; RAM 8 / 16 / 32 KB). 3 configs. Builds 3544 B
      (blhex) / 3020 B (arduino), warning-free.
- [x] **MK64FN1M0VLL12 (NXP/Freescale Kinetis, M4F)** — 3rd ARM VENDOR (after Atmel/
      Microchip and ST). 4th ARM flash IP: **FTFE** (FCCOB command file, 4 KB sector /
      8 B phrase), launch executed FROM RAM (.ramfunc) since the BL shares flash block 0
      with the app. Two Kinetis-isms in startup: reset watchdog disable + flash config
      field @ 0x400 (FSEC=0xFE unsecured). MCG kept in FEI reset mode (~20.97 MHz).
      Vendored Freescale BSD-3 CMSIS header. Builds 3724 B.
- [x] **MK66FN2M0VMD18 (NXP Kinetis, M4F)** — SIBLING of the MK64FN1M0: SAME FTFE flash
      IP (4 KB sector / 8 B phrase, FCCOB, launch from RAM). REUSES the MK64 FTFE driver,
      UART0 driver, Cortex-M4 startup (watchdog disable + flash config field @ 0x400), HAL
      and transport binding ALL VERBATIM — only the flash size (2 MB vs 1 MB, via the new
      `BL_FLASH_SIZE` config macro), the CMSIS device header (MK66F18.h, BSD-3) and the
      linker MEMORY length differ. Builds 3724 B (blhex) / 3248 B (arduino), warning-free.
- [x] **SAML11E16A** (M23, TrustZone, ARMv8-M baseline) — DONE 2026-06-27 (commit b3af4d2):
      added HAL (NVMCTRL U2802 flash, M23 VTOR jump), SERCOM0 USART driver + app_transport,
      OSC16M clock, bootzone linker (64K/16K, app @0x2000), self-contained
      `config/targets/atsaml11e16a.mk` (-mcpu=cortex-m23, CMSIS core5/core_cm23). Flat device
      header (no DFP). No root Makefile change. Build blhex 3932 B / arduino 3432 B, warning-free.
- [x] **PIC32CK2051SG01100 (M33, ARMv8-M mainline)** — DONE (agent 2026-06-27): FIRST
      Cortex-M33 port, written FROM SCRATCH in `src/pic32ck/` (the dir was empty — startup
      with full ARMv8-M-mainline fault vector table, hal, flat SERCOM/NVMCTRL/PORT/clock
      drivers, hand-written `pic32ck_regs.h`, bootzone linker, `config/targets/*.mk`).
      core_cm33.h from cmsis/core5, -mcpu=cortex-m33. NVMCTRL = SAME51-gen U2409 (8 KB block
      erase, byte ADDR, CMD in CTRLB). Flat header (no DFP reachable); register base addresses
      are plausible placeholders pending the official Microchip DFP — COMPILE+LINK verified
      warning-free, not silicon-validated. Build blhex 3664 B / arduino 3212 B.
- [x] **PIC32CZ8110CA80208 (M33, ARMv8-M mainline)** — DONE (agent 2026-06-27): M33 sibling
      of PIC32CK (same flat IP model, 8 MB flash @ 0x0 / 1 MB SRAM). Own `src/pic32cz/` port +
      `pic32cz_regs.h` + linker + `config/targets/pic32cz8110ca80208.mk`. Build blhex 3664 B /
      arduino 3212 B, warning-free.
- [x] **PIC32CM 1216LS / 2532JH / 5164LE (+LS/LE/MC/PL10 siblings)** — targets + **bootzone
      linker scripts** added (commit `1a7f050`). LS/LE = Cortex-M23 (ARMv8-M baseline, 3932 B),
      MC/JH/PL10 = Cortex-M0+ (3512 B); reuse the shared SAM SERCOM/NVMCTRL/PORT/clock drivers.
      Builds in the gcc `make` sweep (`default` arm-none-eabi). HW validation pending.
- [ ] PIC32CX SG61 (M4), PIC32CK SG/GC/CZ siblings (per-part configs)
- [x] **RP2040 (Raspberry Pi Pico, M0+)** — new vendor (Raspberry Pi); EXTERNAL QSPI
      flash run in place (XIP @ 0x10000000). Particulars handled: 256-byte **boot2**
      stage at the flash origin (bootrom checks a CRC32 in its last 4 bytes, then jumps
      to flash_base+0x100) — RESERVED block + linker `.boot2` section (a CRC-valid boot2
      must be placed there; HW TODO); self-program via the **bootrom flash functions**
      (`connect_internal_flash`/`flash_range_erase` 4 KB/`flash_range_program` 256 B,
      looked up through the ROM table at 0x14/0x18); PL011 UART0 (GPIO0/1), SIO LED
      (GPIO25), VTOR set (M0+ has it). Minimal hand-written regs (no Pico SDK on host).
      Reuses cmsis/core + M0+ startup pattern + shared core/lib UNCHANGED. Builds 3532 B
      (blhex) / 3004 B (arduino), both warning-free. **Flash now RAM-resident**: the whole
      connect→exit_xip→erase/program→flush→enter_xip sequence is one `.ramfunc`
      (`rp2040_flash_op_ram`) the linker copies into SRAM (.data LMA flash / VMA RAM);
      `nm` shows it at 0x20000000 with a flash veneer, IRQs disabled across it. **boot2 CRC
      now real**: scripts/rp2040_boot2_crc.py computes+inserts the CRC-32/MPEG-2 over the
      252-byte block. ⚠️ Remaining HW TODOs: full clock tree (XOSC+PLL) and a vendor boot2
      *body* (the CRC slot is handled, the SSI/XIP-setup code is still a placeholder).
- [ ] RP2350 (Pico 2, M33/Hazard3)
**AVR 8-bit (avr-gcc):**
- [x] **TQFP/QFN-64-2 LCD-AVR group** — ATmega329/329A/329P/329PA (32 KB) + ATmega649/
      649A/649P (64 KB): 7 config-only targets reusing the atmega328p drivers via
      `avr-classic64-common.mk` (CLASSIC_FAR=0, CLASSIC_FCPU=8 MHz int-RC). Build clean:
      atmega329p 3570 B, atmega649p 3564 B (blhex + arduino). The 3 ATmega169/169A/169P/
      169PA (16 KB) are SKIPPED: max 2 KB boot section < ~3.5 KB bootloader — flash too
      small for any personality (documented, not wired).
- [x] **ATmega328P** (Uno) — builds with avr-gcc (blhex, text 3716 B, fits 4 KB boot).
      **Cross-ISA proven**: src/core + src/library compile UNCHANGED on ARM and AVR;
      only the driver layer differs (USART0, SPM flash, no-VTOR jump to 0).
- [x] **ATmega2560** (Mega) — reuses 328P USART/GPIO/HAL/startup; only the flash driver
      differs (FAR/RAMPZ, 256 KB). AVR-family reuse like SAMD20↔21. Builds 3948 B.
- [x] **AT90USB1287** (Microchip/Atmel AVR, USB device, 128 KB) — reuses 328P
      entry/hal/transport-binding + 2560 FAR/RAMPZ flash driver verbatim. Chip-specific:
      USART1 (this MCU has NO USART0 — UDR1/UCSR1A/B/C/UBRR1) + PORTD status LED.
      Boot section 8 KB @ 0x1E000. Builds blhex 3846 B, arduino 2894 B, 0 warning. src/at90usb1287/.
- [x] **ATxmega family (TQFP/QFN-64-1 pin group, 20 devices)** — XMEGA is a DIFFERENT AVR
      core from classic ATmega: flash is self-programmed through the **NVM controller**
      (NOT the SPM bit-fields — `<avr/boot.h>` rejects XMEGA with "does not provide
      bootloader support"). ONE family port in `src/atxmega/` (NVM flash + USARTC0 +
      PORT LED + hal + entry) serves ALL 20 devices; only `-mmcu`, the BOOT section
      `.text` start and `config.h` differ per device (`config/targets/atxmega-common.mk`
      + one wrapper `.mk`/`config.h` each). **NVM flash driver** (`driver_flash_nvm.c`):
      LOAD_FLASH_BUFFER word-by-word (word in R1:R0, in-page offset in Z) then
      ERASE_WRITE_FLASH_PAGE (24-bit byte address in NVM_ADDR0/1/2), each committed by
      the CCP-protected SPM instruction (`_PROTECTED_WRITE_SPM`/inline `out CCP;spm`),
      polling NVM.STATUS.NVMBUSY. **FAR > 64 KB** handled via NVM_ADDR2 + RAMPZ
      (`pgm_read_byte_far` reads). **USARTC0** (PC3=TXD/PC2=RXD), 2 MHz internal-RC reset
      clock, BSEL = F_CPU/(16·baud)-1, 8N1. **PORT** LED via DIRSET/OUTSET/OUTCLR (PR0
      default). Jump-to-app = call 0; stay in BL if app word == 0xFFFF; SWRST software
      reset. Flash page = 256 B (32/64 KB) or 512 B (128/192/256/384 KB), BOOT section
      4 KB (32/64) or 8 KB (128+) at the top of flash, app at 0x0000. Devices: ATxmega
      128A3/128A3U/128C3/128D3/192A3/192A3U/192D3/256A3/256A3B/256A3U/256C3/256D3/32C3/
      32D3/384C3/384D3/64A3/64A3U/64C3/64D3. **All 20 build clean** (blhex + arduino, 0
      warning -Wall -Wextra) under avr-gcc 7.3.0 — including the four the spec flagged as
      possibly unsupported (192A3U, 256A3B, 384C3, 384D3): 7.3.0's device specs DO know
      them (verified by trivial compile + `__AVR_ATxmega…__`/SPM_PAGESIZE/RAMPZ defines).
      Build-verified representatives: atxmega32d3 (32 KB, 256 B page, no FAR) / atxmega128a3u
      (128 KB, 512 B page, FAR, USB) / atxmega256a3u (256 KB, 512 B page, FAR). `-mrelax`
      keeps the 32/64 KB parts (4 KB BOOT) within budget. HW validation pending.
- [x] **AT90CAN128/64/32** (classic AVR 8-bit, on-chip Atmel CAN) REAL build with
      avr-gcc. Reuses the atmega328p drivers VERBATIM (startup/hal/usart/gpio + FAR
      RAMPZ SPM flash from atmega2560 for the 128 KB part, plain SPM for 64/32 KB) via
      config/targets/avr-classic64-common.mk — a device .mk only sets part/BOOT/FAR.
      USART blhex .text: 128=3708, 64=3620, 32=3620 B; arduino .text: 128=2796,
      64=2748, 32=2748 B (0 warning, -Wall -Wextra). NATIVE CAN transport added:
      src/at90can128/driver/can/driver_can_at90can.c drives the Atmel AVR CAN module
      (CANGCON/CANGSTA/CANPAGE/CANCDMOB/CANSTMOB/CANMSG MObs, classic CAN 2.0, 11-bit,
      polled — NOT Bosch M_CAN) behind transport_drv_t; `TRANSPORT=can` builds clean
      (blhex .text=4016, arduino=3104 B). Bit timing 500 kbit/s @16 MHz; HW validation
      (real bus/transceiver/sample point) pending.
- [x] **AVR32DU32** (modern AVR Dx, USB) REAL build with **avr-gcc 15.1.0** — NVMCTRL
      flash (not SPM), modern USART0/PORT; boot region at flash bottom, app above at
      0x1000 (4 KB BOOTSIZE). Vendored avr-libc `ioavr32du32.h`. src/avr_du/. avr-gcc
      knows `-mmcu=avr32du32` (defines `__AVR_AVR32DU32__`) but ships NO DU-family crt,
      and generic `-mmcu=avrxmega3` has no crt either (links empty ~16 B) → built against
      the crt-available proxy **`-mmcu=avr32da32`** (same 32 KB flash / 4 KB SRAM, same Dx
      avrxmega3 core + NVMCTRL IP), with `-D__AVR32DU32__` selecting the port. Sizes:
      blhex text 3748 B (bss 244) / arduino text 2855 B (bss 134); 0 warning -Wall -Wextra;
      blhex fits the 4 KB boot region (348 B spare). HW validation pending.
- [x] **avrxmega3 48p-1 group (13 devices)** REAL build with **avr-gcc 15.1.0** — modern
      AVR, NVMCTRL self-program (not SPM). One family port src/avr_mega0/ (hal_avrxmega3.c
      + 2 flash IP variants) REUSING the avr_du USART/startup/app-transport drivers
      VERBATIM; one config/.mk per device; common.mk = config/targets/avrxmega3-48p1-common.mk.
      megaAVR-0 (ATmega809/1609/3209/4809): NVMCTRL CMD=PAGEERASE/PAGEWRITE, FBUSY, page
      128 B. AVR Dx (AVR32/64/128 DA/DB 48 + the DA48S secure dies): CMD=FLPER/FLWR,
      FBUSY/EEBUSY, FLMAP window for the 128 KB parts, page 512 B. The "...DA48S" parts
      have no avr-gcc device specs → built -mmcu=<non-S> (same IP). Build-verified:
      atmega4809 blhex 3768 B / arduino 2863 B; avr128da48 3874 / 2970; avr32db48 3860 /
      2955; all 13 link blhex 0 warning. HW validation pending.
- [ ] AVR Dx/Ex: remaining packages (DD/EA/EB, other pin groups); finish AVR32DU32 link
**AVR32 (AT32UC3 — needs avr32-gcc):**
- [x] **AT32UC3A0512** REAL build with **avr32-gcc 4.4.7** (Atmel AVR32 GNU toolchain
      3.4.2) via `scripts/build_avr32.sh` (4th ISA; `-mpart=uc3a0512`, NOT in the gcc
      sweep). Compiles + links + .hex clean (-Wall -Wextra, warning-free), text=5232 B
      (blhex), 4584 B (arduino). crt0/EVBA + device .ld auto-selected by -mpart; FLASHC/
      USART/GPIO regs cross-checked against the UC3A datasheet (no address fixes needed).
      ⚠️ Still HW-UNVERIFIED (no board): PM clock tree (BL_UART_MCK), USART pin peripheral
      mux, board LED port/pin, and FLASHC page-buffer clear remain TODO.
- [ ] AT32UC3 A1/A4/B/C/L (per-part configs); verify on real toolchain
**PIC18 8-bit (Microchip — XC8, separate build path):**
- [x] **PIC18F45K50** REAL build with **XC8 v3.10** (free) + local **PIC18F-K_DFP**
      1.15.303 via `scripts/build_xc_pic18.sh` (6th ISA family; NOT in the gcc sweep).
      Reuses the src/pic18 drivers unchanged (startup, hal, EUSART, table-engine flash
      TBLWT+EECON 0x55/0xAA unlock, GPIO). The 46K50 the port was first written against
      is NOT in this DFP; the 45K50 is the same USB 8-bit family (identical EUSART /
      EECON-TBLPTR / I/O) so `-mcpu=18F45K50` + `<xc.h>` cover it. `-DBL_XC8` swaps the
      hand SFR header for `<xc.h>` (same convention as dsPIC's BL_XC_DSC); XC8 auto-defs
      __XC8 to light up the TBLRD/TBLWT/RESET inline-asm intrinsics.
- [~] PIC18F46K50 itself still needs its own DFP (not local); 45K50 stands in for the family.
- [ ] Other PIC18 xxK50 (18F24/25/26K50); add per-part configs
**RISC-V (RV32, riscv64-unknown-elf-gcc):**
- [x] **GD32VF103** (RV32IMAC, Bumblebee/Nuclei) — 5th ISA, toolchain-verified build
      (_start asm, USART0/FMC/GPIO, -nostdlib). Builds 2400 B. Core/lib unchanged.
- [x] **ESP32-C3** (RV32IMC, Espressif, 2nd RISC-V vendor) — toolchain-verified build
      (_start asm in SRAM/IRAM, UART0/GPIO/SPI-flash/HAL, -nostdlib, -march=rv32imc).
      blhex 2432 B / arduino 1904 B. Core/lib unchanged. EXTERNAL XIP SPI flash:
      read via cache window is real; **erase/write now go through the mask-ROM
      esp_rom_spiflash_* routines** (unlock + erase_sector + word-aligned write), bound as
      function pointers in src/esp32c3/soc/esp32c3_rom.h. The program/erase LOGIC is real;
      only the literal ROM entry addresses are best-effort (esp-idf absent — overridable via
      -DESP_ROM_SPIFLASH_*_ADDR=0x...). Minimal hand-written regs (src/esp32c3/soc/).
- [ ] ESP32-C3: CONFIRM the esp_rom_spiflash_* ROM addresses vs esp32c3.rom.ld; verify on HW
- [x] **CH32V307** (RV32IMAFC Qingke V4F, WCH, 3rd RISC-V vendor) — toolchain-verified
      build (_start asm calqué gd32, USART1/FLASH/GPIO/RCC, -nostdlib). blhex 2400 B /
      arduino 1876 B. Core/lib unchanged. WCH clones the STM32F1 IP: FPEC flash
      (KEYR 0x45670123/0xCDEF89AB, CTLR PG/PER/STRT, STATR BSY, ADDR; 4 KB standard page,
      16-bit half-word program) + STM32F1-style USART1 (STATR/DATAR/BRR/CTLR1 on PA9/PA10)
      + RCC->APB2PCENR + GPIOA CFGHR/OUTDR/BSHR. Core is RV32IMAFC but the BL needs no
      float → built on the guaranteed rv32imac/ilp32 multilib (same as GD32). Minimal
      hand-written regs (src/ch32v307/regs/ch32v307_regs.h, clean-room from CH32V307 RM).
- [ ] CH32V307: confirm USART1 PCLK / clock tree (built on IRC8M reset); verify on HW
- [ ] other RISC-V (per-part regs); verify on HW
**dsPIC 16-bit DSC (Microchip — needs XC16):**
- [x] **dsPIC33CH512MP508** port — BUILDS FOR REAL with Microchip **XC16 v2.10 in FREE
      mode** (`scripts/build_xc_dspic.sh`): program 4218 B (blhex) / 3924 B (arduino),
      real Intel-HEX emitted. src/dspic: startup/IVT-GOTO, NVMCON flash erase-page/
      write-row + NVMKEY unlock, UART1, GPIO, hal; 6th ISA family (dsPIC), master core
      only. Requested as "dsPIC32CH" (no such part) → mapped to dsPIC33CH. XC16 has a
      GCC-incompatible CLI + device .gld, so it is NOT in the gcc `make` sweep (separate
      build script). regs header switches to `<xc.h>` under -DBL_XC_DSC; the default
      build uses the hand header (compiles + links clean). HW validation still pending.
- [ ] dsPIC33CH MP503/MP505 (per-part configs); slave-panel programming; on-HW verify (XC16)
- [x] **dsPIC33F "FJ" family** port (`src/dspic33f/`, `scripts/build_xc_dspic33f.sh`) — the
      original 16-bit DSC generation. Classic **NVMCON + NVMKEY** unlock (0x55/0xAA, WR),
      erase-page/write-row from RAM latches, UART1 + GPIO, IVT-GOTO startup. Parts: FJ
      **GP706 / MC706** (64 KB + 128 KB). Builds via **XC16 v2.10 free**, 2486 B text
      (dsPIC33FJ64/128GP706, 64MC706, 128MC706). HW validation pending.
- [x] **dsPIC33E "EP" family** port (`src/dspic33e/`, `scripts/build_xc_dspic33e.sh`) — the
      enhanced 16-bit DSC. NVMCON/NVMKEY flash (double-word program latches), UART1 + GPIO.
      Parts: EP **MU806 / GP806 / MC806 / MC506**. Builds via **XC16 v2.10 free**, 2546 B
      text (dsPIC33EP256MC506/MU806, 512GP806/MC806). HW validation pending.
- [x] **dsPIC33CK single-core family** port (`src/dspic33ck/`, `scripts/build_xc_dspic33ck.sh`)
      — the current dsPIC33C generation, single core (sibling of the master-only dsPIC33CH).
      NVMCON/NVMKEY, UART1 + GPIO. Parts: **MP105 / MC105**. Builds via **XC16 v2.10 free**,
      2522 B text (dsPIC33CK64MC105/MP105). HW validation pending.
- [x] **dsPIC33AK family** port (`src/dspic33ak/`) — the **dsPIC33A core** (NEW generation,
      DISTINCT from dsPIC33CH/33C): 32-bit SFRs, flat 24-bit linear program flash (reset
      @0x800000, IVT @0x800004, program @0x801000), single-core, new UART block
      (UxCON/UxSTAT/UxBRG/UxRXB/UxTXB), NVM via NVMCON/NVMADR/NVMDATA0..3/NVMSRCADR
      (no NVMKEY — dsPIC33A LOCK/builtin unlock). Pin-compatible group **"TQFP/QFN-64-4"**
      (8 devices, same VDD/GND/RESET): dsPIC33AK{256,512}{MC,MPS}{206,506}. Build path =
      Microchip **XC-DSC v3.31.01 in FREE mode** + local **dsPIC33AK-MC DFP 1.4.172**, via
      `scripts/build_xc_dspic33ak.sh` (compile-objs → link with the device `p33AK<part>.gld`
      passed explicitly, else linker falls back to 30Fxxxx → undefined `__reset`). regs header
      includes `<xc.h>` under -DBL_XC_DSC and bridges the driver's DSP_* accessors onto the
      real SFR names so ONE driver source compiles on both paths; flash-geometry constants
      kept OUTSIDE the #if/#else. **4 of 8 devices buildable here**: 256MC206, 256MC506,
      512MC206, 512MC506 (gld+header present). The 4 **MPS** parts (256/512 MPS206/MPS506)
      need the separate **dsPIC33AK-MPS DFP** (NOT installed) — wired in mcu.h/regs, build-
      ready once that DFP is added. NVM erase-page/write-row + unlock are HARDWARE-PLAUSIBLE
      (documented TODO HW: confirm NVMOP encodings + the dsPIC33A unlock + table-read path
      against the family ref. manual / XC-DSC NVM builtin). NOTE: the real build was blocked
      in the authoring session (toolchain-exec permission denied); all SFR symbols were
      statically verified against the installed device header — sizes to be filled on first
      real run of the build script.
- [x] **dsPIC33AK 48-pin (group 48p-2)** + **64-pin low-density (group 64p-6)** — same
      family, more flash sizes: 48p-2 = {256,512}{MC,MPS}{205,505} (MC build real);
      64p-6 = dsPIC33AK{128,64,32}MC106 — all three BUILD REAL via XC-DSC free
      (`scripts/build_xc_dspic33ak.sh <dev>`, .hex emitted), geometry added to regs
      (128K→0x1F000, 64K→0xF000, 32K→0x7000 instr-words from the device .gld).
- [~] **PIC32AK GC (group 64p-6)** — PIC32AK1216/3208/6416 GC41064 (Microchip's new
      "PIC32A" rebadge of the dsPIC33A core). DFP **PIC32AK-GC 1.1.53 is installed** (xc32
      flow), BUT the local **XC32 v5.10 is too old** (rejects `-mprocessor=32AK1216GC41064`:
      "CPU not recognized") — needs a newer XC32 with PIC32A support. Pinout-grouped, build
      pending a newer XC32.
- [ ] dsPIC33AK: install dsPIC33AK-MPS DFP to build the 4 MPS parts; confirm NVM
      unlock/NVMOP + clock (PLL) + PPS UART pin map + LED pin; on-HW verify
**PIC24 F/H/E 16-bit (Microchip — XC16, MCU sibling of dsPIC33):**
- [x] **PIC24F/H/E family** port — new `src/pic24/` (`scripts/build_xc_pic24.sh`). The MCU
      sibling of the dsPIC33 DSC line: SAME **XC16** flow and SAME **NVMCON + NVMKEY**
      (0x55/0xAA) erase-page/write-row flash IP, minus the DSP engine. NVM/UART1/GPIO drivers
      + IVT-GOTO startup. Parts: PIC24F **FJ GA / GB / DA** (GA006/GA202/GA606, GB206, DA206),
      PIC24H **HJ GP** (GP206), PIC24E **EP GP** (256GP206/512GP806). Builds via **XC16 v2.10
      free**: FJ GA006 2424 B, GA202/GA606/GB206/DA206 2484 B, HJ GP206 2424 B, EP GP 2520 B
      text. HW validation pending.
- [ ] PIC24F GA/GB low-pin (28/44-pin) + PIC24FJ-GB USB parts; per-part configs; on-HW verify
**MIPS32 (PIC32M — XC32 + PIC32MX DFP):**
- [x] **PIC32MX795F512L** port — NEW ISA = **MIPS32** (M4K core), built with Microchip
      **XC32 v5.10 in FREE mode** + the local PIC32MX_DFP 1.6.369 via
      `scripts/build_xc_pic32.sh` (`xc32-gcc -mprocessor=32MX795F512L -mdfp=<DFP>`; the
      device `.ld` with the MIPS reset vector @0xBFC00000 + crt0 is pulled automatically).
      src/pic32mx: startup (XC32 crt0 → bl_main), NVMCON flash erase-page(4KB)/write-row
      (512B from RAM via NVMSRCADDR) + NVMKEY unlock (0xAA996655/0x556699AA, set WR),
      UART1 polled, PORTD LED, hal (KSEG0/KSEG1 KVA↔PA, software reset via RSWRST). regs
      header = `#include <xc.h>` + flash geometry (no hand SFR map — XC32+DFP supply them).
      Core src/core + src/library compile UNCHANGED under xc32. Bit positions/SFR names
      cross-checked against the DFP device header (p32mx795f512l.h). NOTE: the actual
      compile must be launched by the parent — this sub-agent was permission-gated from
      invoking xc32-gcc with the new build line (only `--version` was allowlisted), so
      tabulate the real xc32-size figures after the first run. HW validation pending.
      UPDATE 2026-06-27: xc32 confirmed runnable (`/opt/microchip/xc32/v5.10/bin`, not in
      PATH — invoked by absolute path). FIRST REAL build done via `scripts/build_xc_pic32.sh`:
      compiled+linked clean on the very first try, ZERO code changes needed — real xc32-size
      blhex **6612 B** / arduino 6305 B (matches supported-mcus.md #95), valid MIPS32 ELF/HEX
      (reset @0xbfc00000, KSEG0 program flash), core+lib unchanged. So PIC32MX was never
      toolchain-blocked — only permission-gated at authoring time; the port was correct.
- [x] **PIC32MM family** port — new `src/pic32mm/` (`scripts/build_xc_pic32mm.sh`). The
      **microMIPS** MIPS32 microAptiv UC core (16-bit-encoded ISA, distinct from the M4K/
      microAptiv on MX/MZ). NVMCON flash (erase-page/write-row + NVMKEY 0xAA996655/0x556699AA),
      UART + GPIO, KSEG0/1 hal. Parts: **GPM064 / GPL036** (0256GPM064, 0064GPL036). Builds via
      **XC32 v5.10 free**: 4956 B (GPM064) / 4524 B (GPL036) text. Also HOSTS the Microchip
      FS-USB (BDT) device driver `src/pic32mm/driver/usb/driver_usb_pic32mm.c` (see USB below).
      HW validation pending.
- [ ] PIC32MX 3xx-7xx F0xx-F512 (reuse `src/pic32mx`); PIC32MZ EF, PIC32MK MC, PIC32 MT
      (per-part configs); 80 MHz PLL clock setup; HW verify
**PIC16 8-bit (needs XC8, separate build path):**
- [x] **PIC16F1 big list (~65 parts)** — reuses `src/pic16` + extended `pic16f1_regs.h`
      (commit `60bd0af`, `scripts/build_xc_pic16.sh`). Covers the PIC16F/LF enhanced
      mid-range families: 145xx, 15xxx (152xx/153xx/15xxx), 15244/15344, 16xx, 17xxx (1705/
      1713/1719/17146), 18xxx (18325/18345/18445/18855), 19xxx (19176/19186), 1459.
      Builds via **XC8 v3.10 free** ≈3.8 KB program words per part. HW validation pending.
- [ ] PIC16F13276/17576 + remaining low-density parts; per-part LED/UART pin configs; on-HW verify
**Xtensa (needs xtensa-esp32s3-elf-gcc + ESP-IDF):**
- [x] **ESP32-S3** (Xtensa LX7 dual-core, USB) port — 7th ISA (1st Xtensa),
      3rd Espressif part. EXTERNAL XIP SPI flash like the ESP32-C3 (read via cache
      window real; erase/write = documented stub via ROM SPIFlash, cache-off/IRAM,
      behind -DBL_ESP32S3_HAVE_ROM_FLASH). Xtensa _start (windowed-ABI reset,
      call0 into C, leans on ROM VECBASE; APP core parked), UART0 reused from C3,
      hal/transport contracts + shared core unchanged. ✅ NOW COMPILES + LINKS a real
      .elf with xtensa-esp32s3-elf-gcc 15.2.0 via scripts/build_esp32s3.sh (NOT in
      the gcc make sweep — dedicated path like build_avr32.sh). blhex .text 2164 B,
      arduino .text 1792 B, warning-free (-Wall -Wextra), IRAM/DRAM map sane. Link
      fix: Xtensa l32r reads literals at a NEGATIVE offset, so the linker now places
      .init.literal ahead of _start; -lgcc resolves __bswapsi2 under -nostdlib.
      Regs compiled as-written (still TRM-sourced, not silicon-verified). src/esp32s3/.
- [ ] ESP32-S3: full Xtensa vector table at VECBASE; real ROM flash path; verify on HW
- [ ] other Xtensa: ESP32, ESP32-S2 (per-part regs/cores)
> Driver layer must abstract: VTOR vs no-VTOR, AVR SPM, NVMCTRL/EEFC/FPEC/FTFE,
> AVR32/MIPS/PIC16/dsPIC-NVMCON flash + jump models.

### Host / PC tooling — directive #30/#31/#51
- [x] `host/{python,c,java}/` uploaders speak blhex; all 3 cross-checked vs the C engine
      by `make test-interop` (selftest + dry-run→engine, host↔firmware ✅)
- [x] add real serial paths: C POSIX termios + Win32 DCB (`host/c/serial.h` +
      `serial_posix.c` + `serial_win32.c`, picked by `#ifdef _WIN32`); Java jSerialComm
      via reflection (optional jar, `make host-java` green without it); pyserial done.
      Enable real serial with `--port /dev/ttyUSB0 --baud 115200`
- [ ] OS: Windows/Linux/macOS/BSD · Arch: x86-64/x86/arm64/arm32/riscv64
- [ ] SBC host platforms: RPi Zero/2/3/4/5 + competitors (BeagleBone/Orange/Radxa/Jetson)
- [ ] Speaks `blhex` + standard personalities (bossac-like, avrdude-like); proto spec in `docs/`

### Per-MCU hardware docs & PCB compatibility — directive #50
- [x] `docs/mcu/` README (template) + compatibility matrix + SAMD20J18 example
- [ ] One `docs/mcu/<PART>.md` per target (package, pinout, alt-func, supply)
- [ ] Fill the compatibility matrix; pick reference board(s) per compatible group (G1 first)

### Per-device portages
- [ ] `src/<device>/Arduino/{core,variants,libraries,system}` from arduino packages (#43)
- [ ] `src/<device>/Zephyr/` and `src/<device>/FreeRTOS/` ports (#44) — RTOS for test apps only

### Toolchains — directive #48 (ALL INSTALLED + used 2026-07-03)
- [x] Free suites installed + used via `scripts/setup_toolchains.sh` (arm/avr/riscv/openocd):
      arm-none-eabi-gcc + riscv64-unknown-elf-gcc (`/usr/bin`), modern avr8
      (`~/avr8-gnu-toolchain-4.0.0.52`), openocd.
- [x] Manual suites installed + used this session (one line, deduplicated): XC8 v3.10
      (+v2.49) (PIC16/PIC18), XC16 v2.10 (PIC24/dsPIC33F/E/CK/CH), XC32 v5.10 (PIC32-MIPS/
      MM), XC-DSC v3.31 (dsPIC33AK), AVR32 GNU 3.4.2 (AT32UC3), avr32-gcc, xtensa-esp
      15.2.0 + ESP-IDF (ESP32/-C3/-S3).
- [x] `./configure` (GNU autoconf) and `cmake` both autodetect all 9 suites (arm/avr/riscv/
      avr32/xtensa/xc8/xc16/xc32/xc-dsc) — see `docs/autoconf-detect.md`, `docs/cmake-autodetect.md`.

### Tests (per workflow)
- [ ] Extend host unit tests (hexparse, stk500, blhex, transport autoprobe)
- [ ] System tests per target (emulate where possible; real HW when connected)

---

## 🚀 RELEASE (on Pierre's request only) — workflow §RELEASE
- [ ] Full cycle pass on all available targets
- [ ] Doxygen (C) docs
- [ ] `readme.md` (brief/objectives, prerequisites, install/flash, features, usage)
- [ ] `revision.md` (changelog)
- [ ] Deliverables: per-target `.hex` (+ `.bin`/`.elf`)
