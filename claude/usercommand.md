# Command / instruction log — Pierre

> All received instructions, in chronological order, quoted as closely as possible.
> Verbatim quotes are kept in their **original language (French)**; surrounding notes
> are in English.
> Format: date — instruction — interpretation / action.

---

## 2026-06-19

### #1 — Start the bootloader project
> « prend un workflow de code embarquer, on va developper un boot loader »

**Interpretation:** start an embedded bootloader development project, with a real
embedded dev workflow (cross toolchain, build/flash/debug).
**Action:** explored the directory (empty), checked the ARM toolchain (present),
proposed scoping (target MCU + BL type).

### #2 — Create the `claude/` logbook
> « en debut de project, creer un rep claude/ ou tu stock toutes les commande que
> je te donne dans ./claude/usercommand.md et tu stock aussi tous ce qui est relatif
> au workflow, methode de developpement aussi dans ce repertoire dans different
> fichier, consider ce project comme un tutoriel pour toi pour apprendre a travailler,
> et tu prend tes note, tu memorise, dans ce repertoire les methodes, la
> structuration, ..... tout ce qui t'es utile »

**Interpretation:** set up a `claude/` directory as the project's working memory.
Systematically record: (a) received commands/instructions in `usercommand.md`,
(b) workflow, dev methods, structuring, and anything useful, split across thematic
files. The project is a **tutorial** to learn how to work well.
**Action:** created `claude/` with `README.md`, `usercommand.md`, `workflow.md`,
`methods.md`, `structure.md`, `decisions.md`. Kept up to date every turn.

### #3 — Development workflow definition
> « au niveau workflow on travail de la maniere suivante, quand je te donne des
> directive, tu complete un fichier ./spec.md, de la tu en deduit une implementation
> et les choses a faire que tu note dans todo.md, puis tu implemente, tu fais des
> test unitaire (documenter dans ./unit-test.md) et des test systems (documenter dans
> ./test.md), apres implementation tu verifie la compilation sur 1 ou toutes les
> targets possible. une fois compiler tu verifie les test unitaire, et puis les test
> globaux, puis tu execute sur cible si c'est possible, avec du verbose, que tu
> analyse a la fin pour verifier le bon fonctionnement. puis tu fais une derniere
> verification en compilation optimiser sans verbose/debug ; quand je demande une
> release tu fais toutes les etape precedente, puis tu documente le code en doxygen
> pour le c en javadoc pour le java ; tu creer/complete un fichier readme.md qui list
> les element habituel, un brief avec les objectif de l'app, les prerequis, comment
> l'installer/la programmer, les features, et comment l'utiliser ; tu creer un fichier
> revision.md avec les element de la revision, le changelog ; puis tu fais la release
> des deliverable, pour l'embedded, un hex »

**Interpretation:** adopt a formalized dev cycle (see `workflow.md` § PROCESS).
Pipeline per directive: `spec.md` → `todo.md` → implementation → unit tests
(`unit-test.md`) + system tests (`test.md`) → compile (1..N targets) → run unit tests
→ run global tests → run on target in **verbose** + analyze → re-compile **optimized,
no verbose/debug**. On **release** request: all the above + code docs (Doxygen C /
Javadoc Java) + `readme.md` + `revision.md` (changelog) + deliverables (embedded: `.hex`).
**Action:** encoded the process in `workflow.md`; created skeleton files
`spec.md`, `todo.md`, `unit-test.md`, `test.md` at the project root.

### #4 — Language rule
> « N.B. tout les md sont en anglais, et tu echange avec moi avec ma langue
> (la le francais) »

**Interpretation:** all Markdown files must be written in **English**; conversation
with Pierre stays in **his language** (currently French). Verbatim instruction quotes
in this log stay in their original language (they are citations).
**Action:** rewrote all `claude/*.md` and root work files in English; kept replying
in French. Recorded the rule in `README.md` and `methods.md`.

### #5 — Generic multi-MCU bootloader (scope)
> « on va faire un bootloader generic pour marcher avec different MCU, notemant ceux
> de arduino uno mega due zero, ..... et ATSAMC21 ATSAMD21 ATSAML11 PIC32CK* PIC32CZ* »

**Interpretation:** the bootloader must be **portable across heterogeneous MCUs** —
one codebase, per-target binaries. Target set spans **two different ISAs**:
- AVR 8-bit: Arduino Uno (ATmega328P), Mega (ATmega2560).
- ARM Cortex-M: Due (SAM3X8E / M3), Zero (SAMD21 / M0+), ATSAMC21 (M0+),
  ATSAMD21 (M0+), ATSAML11 (M23 / TrustZone), PIC32CK* (M33), PIC32CZ* (M33).
Genericity ⇒ common core (protocol, state machine, CRC, memory abstraction) + thin
arch/MCU **porting layer** (startup, flash driver, clock, comm peripheral).
Resolves decision **D1**.
**Action:** fed scope into `spec.md`, derived `todo.md`; updated `decisions.md` (D1).

### #6 — Multiple transports + config-driven build
> « il supportera plusieurs protocol, I2C, CAN, LIN, USART, SPI, USB, sur different
> jeux de pins, l'environnement est un gcc avec les makefile, et une suite de fichier
> de config pour adresser les differentes target, il peux supporter plusieurs protocol »

**Interpretation:** the bootloader must support **multiple communication transports** —
I2C, CAN, LIN, USART, SPI, USB — selectable, on **different pin sets**, and possibly
several at once. Build environment = **GCC + Makefiles** plus a **suite of config files**
to address the different targets (per-target config selecting MCU, transport(s), pin mux,
clock, memory map). Resolves/expands decision **D2**.
**Action:** added a Transport Abstraction Layer + a config-file system to `spec.md`;
updated `decisions.md` (D2); extended `todo.md`. Confirmed toolchains: `avr-gcc` 7.3.0,
`avr-objcopy`, `avrdude`, `arm-none-eabi-gcc` 13.2.1, `openocd` present; no QEMU/simavr.

### #7 — Which protocols could we add? (question)
> « quel sont les protocole que l'on pourrait ajouter ? »

**Interpretation:** brainstorm of additional transports/update-protocols beyond
I2C/CAN/LIN/USART/SPI/USB.
**Action:** answered in chat; candidate list captured in `spec.md` §4.2/§4.3.

### #8 — Fetch existing implementations into ./extern/
> « je veux que tu cherche sur internet les implementation qui existe, et les copie
> dans ./extern/ »

**Interpretation:** research existing open-source bootloader implementations online and
copy/clone them into `./extern/` as reference material.
**Action:** web search + shallow git clone of the most relevant repos for our target set
(Optiboot for AVR, uf2-samdx1 for SAMD, Arduino SAM-BA, MCUboot multi-arch, Microchip).

### #9 — Include Arduino + manufacturer app-note implementations (Atmel/Microchip, ST, NXP)
> « inclus les implementation arduino, et les implementation appnotes des constructeur
> ATMel microchip STM, NXP, et que tu support au moins un de leurs produit »

**Interpretation:** add Arduino implementations and manufacturer app-note bootloaders
from Atmel/Microchip, STMicroelectronics, NXP; and **support at least one product per
manufacturer**. Adds STM32 and NXP (Kinetis/LPC) to the target set.
**Action:** cloned ST Open Bootloader (`stm32-mw-openbl` + `stm32wl-openbl-apps`),
NXP Kinetis MCUBOOT (`NXP_Kinetis_Bootloader_2_0_0`), OpenBLT (multi-vendor),
ArduinoCore-avr; updated target table in `spec.md`/`decisions.md` to add an ST and an
NXP product. extern/ ≈ 3.2 GB (pruned .git from shallow clones; disk at 93%).

### #10 — Three-layer architecture + pluggable applications
> « l'implementation sera architecturer avec au moin une couche driver qui relira les
> acces registre a des api commune entre toute les produits pour des action elementaire,
> une couche protocole, qui gerer le protocol a un niveau assez abstrait une fois la
> configuration faite, et une couche aplicative qui gerer le comportement du bootloader.
> il pourra avoir plusieur application possible, par example une compatible avec le
> protocol bootloader arduino, une compatible avec les STK500, ... »

**Interpretation:** mandate an explicit layered architecture:
1. **Driver layer** — wraps register accesses into a **common API** shared across all
   products, for elementary actions (GPIO, flash, clock, comm peripheral).
2. **Protocol layer** — handles the protocol at an abstract level, once configured.
3. **Application layer** — bootloader behavior; **multiple selectable applications**
   (personalities), e.g. Arduino-protocol-compatible, STK500-compatible, etc.
**Action:** restructured `spec.md` §3 to these 3 layers + application personalities;
updated `decisions.md` D3 (protocol → pluggable app personalities). Created
`extern/README.md` inventory of fetched references.

### #11 — Plan SAM-BA / Arduino / STK600 personalities; which other standards exist?
> « ok prevois une couche applicative compatible samba, arduino STK600, ; quel autres
> standard existe ? »

**Interpretation:** lock these application personalities (SAM-BA, Arduino, STK500/STK600)
into the application layer, and enumerate the other standard bootloader/programming
protocols that exist (to plan future personalities).
**Action:** added an Application Personalities catalog to `spec.md` §4.4 (planned +
candidate standards); extended `todo.md`; answered the standards survey in chat.

### #12 — Plan USB standards: USB-DFU, USB-UF2, USB-HID bootloader
> « ok prevois les standard USB - DFU ; USB-UF2 ; USB-HID bootloader »

**Interpretation:** add three USB-class personalities to the locked/planned set:
USB-DFU (USB-IF DFU class, `dfu-util`), USB-UF2 (MSC drag-drop), USB-HID bootloader.
These run on the USB-CDC/MSC/HID transport and require a USB device stack in the driver
layer; they apply only to USB-capable targets (Due, Zero, SAMD21, PIC32CK/CZ, STM32, NXP;
not AVR Uno/Mega).
**Action:** moved `dfu`/`uf2`/`hid` from candidates to planned in `spec.md` §4.4;
added a USB-stack dependency note; extended `todo.md` Phase 3b.

### #13 — Plan CAN/RS485 & serial personalities
> « et CAN / RS485 : ISO-TP + UDS ; CANopen ; Modbis RTU/Ascii ;; XCP ; MCUBOOT ;
> YMODEM YMODEM ZMODEM avec peut etre different applicatif »

**Interpretation:** add bus/industrial & serial personalities to the planned set —
ISO-TP (ISO 15765-2) + UDS (ISO 14229) over CAN; CANopen (SDO download); Modbus
RTU/ASCII over RS-485/UART; XCP; MCUboot/SMP; and the XMODEM/YMODEM/ZMODEM family over
UART. "avec peut etre different applicatif" = some of these may expose several
application variants.
**Action:** moved these from candidates to planned in `spec.md` §4.4 (new bus/serial
table); extended `todo.md`.

### #14 — Add AT90CAN128 and AT90USB1287 targets
> « ajoute l'AT90CAM128 AT90USB1287 »

**Interpretation:** add two AVR 8-bit targets (read AT90**CAN**128, not CAM):
- **AT90CAN128** — AVR with on-chip CAN controller → enables CAN personalities
  (`uds`/`canopen`/`xcp`) on AVR (ref: Atmel AVR070/AVR071 CAN bootloader).
- **AT90USB1287** — AVR with USB device → enables USB DFU/FLIP on AVR.
Both flash via SPM (boot section), built with `avr-gcc`.
**Action:** added both to the target tables in `spec.md` §2 and `decisions.md` D1;
updated the USB-capability footnote (AT90USB1287 = USB-capable AVR exception).

### #15 — Driver-layer code architecture
> « commence a architecturer les code example : src/<CPU>/driver/<IP>/driver_xxxx_Vyyy.c ;
> pour l'IP xxx de version yyy »

**Interpretation:** lay out the driver layer as `src/<CPU>/driver/<IP>/driver_<ip>_V<ver>.c`,
where `<IP>` is a peripheral block and `<ver>` its version — Microchip's versioned-IP
model (each peripheral has a module version code, e.g. SAMD21 SERCOM = U2201). A given IP
version can be shared by several CPUs → driver reuse.
**Action:** extracted real SAMD21 IP versions from CMSIS-Atmel headers (sercom V2201,
nvmctrl V2207, port V2210, gclk V2102, pm V2206, sysctrl V2100, tc V2212, tcc V2213,
eic V2217, adc V2204, dac V2214, wdt V2203, usb V2222); documented the convention in
`structure.md`; scaffolded `src/samd21/driver/<ip>/driver_<ip>_V<ver>.{c,h}`.

### #16 — Protocol-library code architecture
> « et src/libraray/<protocol>/*.c/*.h »

**Interpretation:** the protocol layer (layer B) lives in `src/library/<protocol>/`
(*.c/*.h) — a library of reusable wire-protocol implementations (stk500, samba, xmodem,
dfu, uf2, isotp, uds, canopen, modbus, xcp, mcuboot) + helpers (crc, hex parse) used by
the application personalities.
**Action:** created `src/library/<protocol>/` scaffolding (crc, stk500 to start).

### #17 — Application-layer code architecture (personalities)
> « et src/app/arduino/*  src/app/stk600/* »

**Interpretation:** the application layer (layer C) lives in `src/app/<personality>/`;
start with `src/app/arduino/` and `src/app/stk600/`. Each app orchestrates behavior and
binds a protocol library + the driver layer.
**Action:** scaffolded `src/app/arduino/` and `src/app/stk600/`; added interface headers
`include/{hal,transport,bl_protocol,bl_app}.h`.

### #18 — Order of work: design APIs (.h) — libraries first, then drivers
> « une fois l'arborescence faite, pense au api *.h) des library, puis des drivers »

**Interpretation:** after the tree exists, design the public APIs as headers (*.h):
**library APIs first**, then **driver APIs**.
**Action:** writing library `*.h` then driver `*.h` before any implementation.

### #19 — Implement .c last
> « et a la fin tu implementes les *.c »

**Interpretation:** implement the `*.c` only at the end, once all the APIs are designed.
**Action:** `*.c` left as deferred stubs until the API design pass is complete.

### #20 — Memorize this method
> « c'est la methode, memorise la »

**Interpretation:** this ordering is the standard method for this project — memorize it.
**Action:** saved to persistent memory ([[bootloader-code-method]]) and to
`claude/methods.md`.

### #21 — Implementation strategy + periodic context save
> « pour l'implementaiton, fai un protocole a la fois, et un mcu a la fois ou un type de
> driver a la fois mais sur tout les mcu, de maniere a rester consistant, et efficace par
> rapport a ton usage memoire, sauve ton context toutes les 10 minutes »

**Interpretation:** when implementing, work in narrow consistent slices — **one protocol
at a time**, and either **one MCU at a time** OR **one driver type at a time across all
MCUs** — never a broad sprawl. Stay consistent and **memory-efficient** in my own working
context. **Checkpoint my context (logbook + memory) ~every 10 minutes** / at each natural
batch boundary so progress is never lost.
**Action:** recorded the strategy in `workflow.md`/`methods.md`; adopting periodic
checkpoints to `claude/` + persistent memory.

### #22 — Keep learning notes
> « et pense a predre des notes sur ton aprentissage. »

**Interpretation:** maintain a running log of what I learn while working.
**Action:** created `claude/learning.md` and will append learnings continuously.

### #23 — Use ask.md for questions (async)
> « creer un ask.md si tu as des question »
> « j'y repondrerai par momment »

**Interpretation:** instead of blocking with interactive questions, accumulate my open
questions in a root `ask.md`; Pierre answers them from time to time (asynchronously).
**Action:** created `ask.md` with the current open questions; will keep appending and
read Pierre's answers there. Default behavior: pick sensible defaults and proceed, log
the question rather than stall.

### #24 — Persist all authorizations in claude/permission.md
> « sauvegarde aussi toutes les autorisation que je te donne pour ne pas me les redemander
> plus tard dans cette session ou une autre (toujours dans ./claude/permission.md) »

**Interpretation:** record every authorization/permission Pierre grants in
`claude/permission.md`, so I never re-ask for it — this session or a future one.
**Action:** created `claude/permission.md` capturing the standing permanent autonomy plus
the session-specific authorizations; will append any new authorization as it is given.

### #25 — Re-read ask.md before writing it
> « avan d'ecrire ask.md, verifie si je l'ai ecris en dernier »

**Interpretation:** before editing `ask.md`, always re-read it to check whether Pierre
wrote/answered last, so I never clobber his answers (he edits the same file
asynchronously).
**Action:** standing rule — `Read ask.md` immediately before any edit to it; merge his
answers, never overwrite. Recorded in `methods.md`/`permission.md`.

### #26 — Answer Q2: document per-option code-size cost; favor small footprint
> (answer written by Pierre in ask.md Q2)
> « il y aura plusieurs option, il serait bien de documenter le cout de chaque option,
> example base 4kB, +I2c 1KB, +SAMBA 1kB, ... il peut etre prudent de prevoir des
> implementation peu couteuse en taille de code. »

**Interpretation:** multiple build options will exist; **document the code-size cost of
each** (base + each transport + each personality), e.g. base 4 KB, +I2C 1 KB, +SAM-BA
1 KB… And **design low-footprint implementations** (size is a first-class constraint).
**Action:** created `size-budget.md` (per-feature cost table, estimated now / measured
later); added a footprint NFR to `spec.md`; size will be tracked via `arm-none-eabi-size`
per feature.

### #27 — Answer Q3: support transport/pin-mux autoprobe
> (answer written by Pierre in ask.md Q3)
> « yes autoprobe feature could be interesting, example support of usart on pin
> PA00/PA01 or PB00/PB01 or ... and/or support of I2C on pin xxx or yyy »

**Interpretation:** add an optional **autoprobe**: at boot, try a configured list of
**(transport, pin-mux) candidates** — e.g. USART on PA00/PA01 OR PB00/PB01, and/or I2C
on alternative pins — and use the first one that detects host activity. Keep it optional
(code-size cost) and config-driven.
**Action:** extended `transport.h` with a candidate list + `transport_autoprobe()` and an
optional per-driver `probe()`; documented in `spec.md` §3.2; added a size note (autoprobe
is an opt-in feature in `size-budget.md`).

### #28 — Answer Q4: lock STM32F407 + NXP MK64F
> (answer written by Pierre in ask.md Q4) « STM32F4 & Kinetis K64 (MK64F) ok »

**Interpretation:** confirm the concrete ST and NXP first targets — STM32F407
(Cortex-M4, FPEC flash) and NXP MK64F (Cortex-M4, FTFE flash).
**Action:** locked in `ask.md`/`spec.md`; driver dirs `src/stm32f4/`, `src/kinetis/`
already scaffolded; will use these parts' memory maps when their ports come up.

### #29 — Answers Q5–Q8 + implement first: ATSAMD20 USART, arduino-like
> « read ask.md, and implement 1st atsamD20 usart, arduino like »
> Q5: « yes crc ». Q6: « according to standard protocol, we will do also our own apps,
> on this on address, size, data, crc will be managed; and multi protocol at same time
> on multiple pins ». Q7: « always respect licences; if we reuse something, our own code
> will be opensource with a licence, to not be engaged juridically, but keeping authors
> names and location of original source code ». Q8: « start like this but at end our
> bootloader app will support, per binary, just 1 cpu at a time, but multiple protocol
> (I2C, usart, usb, ...) on multiple optional pins, defined by a config.h file with a
> list of protocols, and per protocol a list of pin/ioset ».

**Interpretation:**
- Q5 → integrity = **CRC only** for v1.
- Q6 → support **standard protocols** + **our own app** framing (address/size/data/crc);
  **multiple protocols simultaneously on multiple pins**.
- Q7 → **respect licenses**; our code is **open-source under our own license**, crediting
  original **authors** and **source location** whenever we reuse/learn from a reference.
- Q8 → **one CPU per binary**, but **multiple protocols on multiple optional pins**,
  selected by a **`config.h`** holding a protocol list and per-protocol pin/IO-set list.
- **Implement now:** ATSAMD20 (concrete part **ATSAMD20J18**, Xplained Pro), **USART**
  transport, **arduino-like** personality.
**Action:** found SAMD20J18 CMSIS in `extern/.../ATSAMD20J18_DFP` + a reference SAMD20
`uart_bootloader`. Noted SAMD20/D21 share IP versions (driver reuse). Implementing the
first slice with attribution per Q7. Marked Q5–Q8 resolved in `ask.md`.

### #30 — Roadmap after first slice: all MCUs/apps/protocols + our protocol + host tools
> « and after continue on all micro, and all apps, and all protocol, define our own
> protocol to be close to hex intel plus some addition point; plan also an apps for the
> PC/host. une implementation in c; one in java, targeting windows, linux, x86 arm32
> arm64 64bit and top 5 of architecture an OS (windows/mac/linux .../...) »

**Interpretation:** after the SAMD20 slice, generalize to **all MCUs, all apps, all
protocols**. Define **our own wire protocol**, close to **Intel HEX** with **extensions**
(addr/size/data/CRC + commands). Plan a **PC/host application** (the uploader): **one in
C**, **one in Java**, cross-platform — **OS:** Windows/macOS/Linux (top 5), **arch:**
x86/x86-64/arm32/arm64 (top 5).
**Action:** added our protocol `blhex` to `spec.md` §4.5 + lib dir `src/library/blhex/`;
added host-tooling section `spec.md` §11 and `host/{c,java}/` plan; extended `todo.md`
with the generalization + host phases.

### #31 — Plan Raspberry Pi (Zero,2,3,4,5) + main competitors
> « prevois aussi les raspberry pi zero 2 3 4 5, et les principaux concurrent. »

**Interpretation:** RPi Zero/2/3/4/5 are Linux SBCs (application processors), not MCUs →
plan them (and competitor SBCs: BeagleBone, Orange/Banana Pi, Radxa/Rock, Odroid, Jetson)
primarily as **host platforms** for the uploader (arm32/arm64 Linux). Also fold in the
**RP2040/RP2350 (Pico)** MCUs as bootloader targets. Bare-metal bootloader on the SBCs
themselves = open question (ask.md Q9).
**Action:** added RPi + competitor SBCs to `spec.md` §11 host platforms; logged Q9 to
disambiguate host-vs-target; added Pico MCUs to the target backlog.

### #32 — Bootloader in boot zone OR as 2nd-stage at app start; linker scripts for both + app
> « prevois que le boot loader peut etre dans la zone de boot ou en debut de l'application,
> comme une 2eme boot par dessus le 1er. prevois les fichier de linker script en
> consequence, pour construire le boot loader mais aussi l'app client. »

**Interpretation:** support two BL placements — (A) **boot zone** (flash start, 0x0) and
(B) **second-stage** at the start of the application area, chained on top of a first-stage
loader. Provide linker scripts for both, plus one to build the **client app**.
**Action:** created `linker/samd20j18_bootzone.ld` (BL@0x0), `linker/samd20j18_boot2nd.ld`
(BL@BL_ORIGIN, VTOR-relocated), `linker/samd20j18_app.ld` (app@APP_ORIGIN, VTOR-relocated);
all parameterized (BL_ORIGIN/BL_SIZE/APP_ORIGIN) with an overflow ASSERT. Vendored CMSIS
core (`cmsis/core/`) + SAMD20 device pack (`src/samd20/cmsis/`), credited in CREDITS.md.

### #33 — Download standard host tools (+ sources) into extern/
> « dans extern tu telechargera les tool standard example stk600.exe, et si possible aussi
> les sources »

**Interpretation:** fetch the standard host/uploader tools into `extern/` (e.g. an
STK600-class tool) and their sources when available.
**Note (one-line, transparency):** the literal `stk600.exe` ships inside Atmel Studio
(proprietary, not freely/legally redistributable as a standalone). The open equivalent is
**avrdude**, which implements `stk500v2`/`stk600`/`arduino`/`avr109`. I fetch open-source
tool **sources** (avrdude, BOSSA/bossac, dfu-util, stm32flash); proprietary `.exe` files
are not downloaded.
**Action:** cloned host-tool sources into `extern/host-tools/` (avrdude, BOSSA, stm32flash).

### #34 — Sign code & commits as zoubata, not Claude
> « tu signe avec le pseudo zoubata : zoubata@yahoo.fr le code source et pas au nom de
> claude »

**Interpretation:** all authorship = **zoubata <zoubata@yahoo.fr>**. Source file headers
credit zoubata; git commits are authored by zoubata and **must NOT carry a
"Co-Authored-By: Claude" trailer** (explicit override of the default).
**Action:** git `user.name=zoubata`, `user.email=zoubata@yahoo.fr` (repo-local); SPDX +
copyright header (zoubata) on our source files; no Claude attribution in commits.

### #35 — Create a git repo; commit on each major compile-OK / tests-OK
> « tu creer un git, et tu commit a chaque fois qu'il y a un dev majeur avec un compile
> ok; ou les tests ok »

**Interpretation:** `git init` the project; commit at every **major milestone that builds
(compile OK) or whose tests pass**.
**Action:** initialized git, `.gitignore` (extern/, build artifacts), LICENSE (Apache-2.0,
© zoubata). Commit policy: baseline now, then a commit per compile-OK/tests-OK milestone.

### #36 — System tests: BL in application area + a basic UART app, on Arduino targets
> « pour les teste system, tu fera des bootloader dans la partie applicative, et une app
> basic qui communique sur l'uart, ont fera des test sur cible arduino, je les
> connecterai plus tard »

**Interpretation:** for system tests, build the bootloader **placed in the application
area** (2nd-stage / app placement, linker `samd20j18_boot2nd.ld`/`app.ld` from #32) so it
can be loaded onto a board that already has its factory bootloader. Also build a **basic
test app that talks over UART** (blink + banner/echo) to prove the BL→program→jump→run
chain. Tests run on **real Arduino targets**, which Pierre connects **later**.
**Action:** updated `test.md` with this strategy; planned a `test/app_uart/` basic UART
app + an app-area BL build profile; will have artifacts ready for when HW is connected.

### #37 — Never mix Pierre's pro / personal / code-signature identities
> (instruction: keep his professional account, his personal account, and his code
> signature/author separate; they may differ — details intentionally NOT stored in-repo.)

**Interpretation:** Pierre has three separate identities (a **professional** account, a
**personal** account, and the pseudonymous **code/commit signature** `zoubata@yahoo.fr`).
Never mix them. The real pro/personal addresses are **redacted here on purpose** and kept
**only in private `~/.claude` memory** (directive #38) to avoid an in-repo leak.
**Action:** verified git author = `zoubata <zoubata@yahoo.fr>`; all code/commits use the
zoubata signature only. Identity details live solely in private memory [[pierre-identities]].

### #38 — Store identity details only in ~/.claude (avoid in-repo leak)
> « pour le point identité, stoke le uniquement dans ~/.claude stp, sinon c'est deja une
> fuite »

**Interpretation:** the pro/personal email details must live **only under `~/.claude`**
(private), never inside the project tree (which is git-tracked / publishable) — otherwise
it is already a leak.
**Action:** redacted the real emails from this in-repo logbook (above); kept the full
details only in `~/.claude/.../memory/pierre-identities.md`. Verified `grep` finds no
real-email occurrence anywhere in the project tree.

### #39/#40 — Pause 4h then resume; then "continue"
> « met toi en pause pour 4h et rependre la ou tu en etait » … then « continue »

**Interpretation:** pause 4h and resume where I left off; then Pierre said `continue`,
lifting the pause → resume immediately.
**Action:** wrote `claude/RESUME.md` checkpoint, then on `continue` resumed the SAMD20
implementation directly (no wakeup scheduled).

### MILESTONE — ATSAMD20J18 USART arduino-like: first COMPILE-OK ✅
Implemented the full first slice (#29) and it builds + links: SAMD20 drivers
(gclk U2102, port U2210, nvmctrl U2207, sercom U2201 USART), startup, hal, core
(transport, image manager, crc), SAM-BA personality, arduino app, 3 linker scripts,
config + Makefile. `arm-none-eabi-size`: **text 3032 B** (`-Os`), `.hex`/`.bin` produced.
Discovered + fixed a CMSIS-pack-style mismatch (vendored the **legacy CMSIS-Atmel samd20**
pack matching the driver code style instead of the 2022 flat DFP). → git commit (zoubata).

### #41 — Add backlog targets: AT32UC3A1/A4/B/C/L, PIC32MX/MZ, SAME51
> « ajoute en todo le support des : AT32UC3A1 AT32UC3A4 AT32UC3B AT32UC3C AT32UC3L
> PIC32MX PIC32MZ SAME51 »

**Interpretation:** add these to the target backlog. Notable: **AT32UC3*** = Atmel
**AVR32** (a 3rd ISA), **PIC32MX/MZ** = **MIPS32** (a 4th ISA), **SAME51** = ARM
Cortex-M4F. The driver layer will need AVR32 + MIPS ports (toolchains avr32-gcc / xc32).
**Action:** added to `todo.md` Phase 4d.

### #42 — Add backlog targets: ESP32-S3, STM32G431, AVR Dx (32DB28/64DA32/128DB48)
> « et ESP32-53 STM32G431 AVR32DB28 AVR64DA32 AVR128DB48 »

**Interpretation:** add to backlog. "ESP32-53" read as **ESP32-S3** (Xtensa LX7 — a 5th
ISA). **STM32G431** = ARM Cortex-M4. **AVR32DB28 / AVR64DA32 / AVR128DB48** = the modern
**AVR Dx** 8-bit family (new NVMCTRL; NOT the AVR32 UC3 line).
**Action:** added to `todo.md` Phase 4e.

### #43 — TODO: per-device Arduino portage in src/<device>/Arduino/
> « en todo : dans src/<device>/Arduino/ tu mettera les portage de
> /home/pierre/.arduino15/packages/arduino/hardware/1.6.11/*/ (core/variants/libraries/
> system) pour touts ces cpu »

**Interpretation:** for each target device, add an `src/<device>/Arduino/` tree porting the
Arduino runtime (**core / variants / libraries / system**) from the matching Arduino
hardware package under `~/.arduino15/packages/arduino/hardware/<arch>/<ver>/` (e.g. sam
1.6.11 for SAM3X/Due, samd 1.8.14 for SAMD21, avr 1.8.8, …). Lets us build Arduino-style
client/test apps per device and reuse the Arduino HAL. Backlog (TODO only for now).
**Action:** added to `todo.md` (new Phase 6b — per-device Arduino portage).

### #44 — TODO: per-device Zephyr and FreeRTOS ports
> « en todo dans ./src/<device>/Zephyr/ tu mettera un port de zephyr pour chaque cpu,
> idem avec un port de FreeRTOS »

**Interpretation:** for each device, add `src/<device>/Zephyr/` (a Zephyr RTOS port) and
likewise `src/<device>/FreeRTOS/` (a FreeRTOS port). Parallels the Arduino portage (#43)
— gives RTOS-based client/test apps and reuse of each RTOS's HAL/board support per CPU.
Backlog (TODO only).
**Action:** added to `todo.md` (new Phase 6c — per-device Zephyr + FreeRTOS ports).

### #45 — TODO: PIC32 family expansion
> « en todo tu ajoutera le support de PIC32CM PL10 ; PIC32CX SG61 ; PIC32 MT ; PIC32CK
> SG et GC ; PIC32CM LS ; PIC32CM LE ; PIC32CM MC ; PIC32MK MC ; PIC32MZ EF ; PIC32MX »

**Interpretation:** add these PIC32 variants. ARM Cortex-M: PIC32CM PL10/MC (M0+),
PIC32CM LS/LE (M23), PIC32CX SG61 (M4), PIC32CK SG/GC (M33). MIPS32: PIC32MX, PIC32MZ EF,
PIC32MK MC, PIC32 MT.
**Action:** added to `todo.md` Phase 4f, grouped by core (ARM vs MIPS).

### #46 — TODO: PIC16F (8-bit, XC8) + modern AVR (EA/EB/DD/DB/DA)
> « en todo tu ajoutera le support de PIC16F13276 PIC16F13145 PIC16F17576 PIC16F17146
> PIC16F18176 PIC16F152xx PIC16F184xx ; AVR EA ; AVR DD ; AVR DB ; AVR DA ; AVR EB »

**Interpretation:** add PIC16F 8-bit parts (**PIC16 mid-range core = 6th ISA**; toolchain
**XC8**, NOT gcc → needs a separate build path, breaks the gcc-only assumption #6) and the
modern 8-bit AVR families (AVR EA/EB/DD/DB/DA, avr-gcc).
**Action:** added to `todo.md` Phase 4g; flagged the XC8 toolchain divergence for PIC16.

### #47 — "continue" → resume host unit tests
> « continue »
**Action:** resumed implementation — building host unit tests for the protocol layer
(crc, image manager, samba parsing) with a mock HAL. → 14/14 pass, committed (2ee13e1).

### #48 — Add the necessary toolchains
> « ajoute les tools chaine necessaire »

**Interpretation:** provide the cross toolchains for all target ISAs.
**Constraint (one-line):** `sudo` is not passwordless here and disk is ~93% full, so I
can't auto-install system/proprietary toolchains. Installed already: arm-none-eabi-gcc,
avr-gcc. Missing: AVR32, MIPS(XC32), Xtensa(ESP-IDF), PIC16(XC8), RISC-V.
**Action:** wrote `toolchains.md` (full matrix + vendor links) and
`scripts/setup_toolchains.sh` (apt-installs the free ones: arm/avr/riscv/openocd; lists
the proprietary ones to install manually). Pierre runs it via `! sudo bash
scripts/setup_toolchains.sh`.

### #49 — "what's left to develop?" (question)
> « qu'est ce qui reste a developer ? »
**Action:** answered in chat with a done/remaining breakdown (see todo.md).

### #50 — Per-MCU hardware docs + PCB drop-in compatibility analysis
> « tu fera aussi un md part MCU, avec les info package, pinout et alternate function
> pour les comparer, et identifier si il est possible de faire des PCB ou on pourrait
> mettre au choix different MCU avec le meme routable (package drawing/pinout supply/alt) »

**Interpretation:** produce one Markdown per MCU documenting **package, pinout, alternate
functions, supply**; then a **comparison/compatibility matrix** identifying MCUs that are
**footprint + pinout + supply + alt-function compatible** → could share the **same PCB
routing** (place different MCUs by choice on one board). Note: Microchip SAM "J" 64-pin
(D20/D21/DA1/C21/L21/L22) are largely pin-compatible by design — a natural basis.
**Action:** created `docs/mcu/{README,compatibility,SAMD20J18}.md` (template + matrix +
first worked example); added a TODO phase to populate all MCUs.

### #51 — blhex host uploader also in Python
> « pour l'apps bl hex en plus de la version c et java tu fera une version python »

**Interpretation:** the host uploader gets a **third** implementation in **Python**
(pyserial), alongside C and Java.
**Action:** updated `spec.md` §11 (three impls) and `todo.md` host tooling (`host/python/`).

### #52 — TODO: gateway/bridge personality
> « en todo tu ajoute une fonction gateway : ou l'app bootloader, se comporte comme une
> passerel, example a partir de l'usb, il retransmet les trames, en i2c ou spi ou usart,
> ... en fonction des option choisit et sur les pin/IOSET choisit »

**Interpretation:** add a `gateway` personality that **relays frames from one transport to
another** (e.g. USB → I2C/SPI/USART), source/dest transports + pins/IO-set chosen by
config. Use case: program a **downstream MCU through** the bootloader (chained bridge).
**Action:** added to `todo.md` (personalities). Backlog. (Implemented later this session.)

### #53 — Continue: do options 1, 2, 3
> « ensuite tu fais 2 et 3 » (after finishing option 1)
**Action:** delivered host uploaders C+Java (1), SAMD21 port (2), I2C transport (3);
then AVR cross-ISA port and the gateway personality on subsequent "continue"s.

### #54/#55 — Stop asking authorization for safe commands (gcc/grep/echo/cd/for…)
> « ne demande plus d'autorisation sur les comment gcc grep echo, ... »
> « ne demande plus pour un cd ou un for c'est autoriser »

**Interpretation:** auto-allow safe build/inspection/shell commands so Pierre isn't
prompted: gcc/g++/arm-none-eabi-*/avr-*, grep/sed/awk/find, echo/printf/cat/ls/head/tail,
make, python3/java/javac, cd, for/while/if, and the project's working git commands.
**Action:** added a broad wildcard allowlist in `.claude/settings.json` (the harness
keeps re-accumulating exact commands in `settings.local.json`, which I leave to it).
Recorded as standing authorization A8.

### #56 — 3rd transport: SPI target
> (continue) **Action:** added SERCOM SPI-target transport (`driver_sercom_spi_U2201.c`),
selectable via `TRANSPORT=spi`; USART/I2C/SPI now all from one IP behind one
`transport_drv_t`. Builds 2984 B (blhex); no regression.

### continue — CPU support breadth
ATmega2560 (AVR-family reuse, FAR flash), SAM3X8E/Due (Cortex-M3, EEFC/UART/PIO/PMC),
SAMC21 (newer-gen OSCCTRL/MCLK/PCHCTRL). 7 CPUs / 2 ISAs / 3 ARM cores, all compile-OK.

### #57 — Implement the UC3 (AT32UC3 / AVR32)
> « implement aussi les UC3 »

**Interpretation:** add an AT32UC3 (AVR32 — a distinct 32-bit ISA) port.
**Blocker (one-line, honest):** `avr32-gcc` is NOT installed and the Atmel AVR32 / AT32UC3
device headers (ASF) are not present → I can write the port but **cannot compile/verify**
it here. To build it: install the legacy Atmel AVR32 GNU toolchain + AVR32 headers (ASF).
**Action:** implemented the UC3 port (startup/EVBA, FLASHC flash, USART, GPIO, hal) with a
minimal `uc3_regs.h` (flagged UNVERIFIED) + config/.mk (avr32-gcc); excluded from the CI
sweep (no toolchain); documented the blocker in `src/at32uc3/README.md`, `toolchains.md`.

---

## 2026-06-26 — Batch protocoles non supportés (6 personnalités, sub-agents)

Reprise (« resume ») : la slice UF2 B (MSC bulk-only + perso usb-uf2) était en cours
non commitée → validée (host 8/8, .text 4008 B) et commitée (380e026).

Pierre : « regarde les protocoles non supportés » → inventaire (placeholders vides :
xmodem .h seul, uds/isotp/canopen/xcp/modbus/mcuboot/hid vides).

Puis implémentation par **sub-agents** (1 protocole = 1 agent ; plafond 2 agents //) ,
chaque agent ne touche QUE ses fichiers et rapporte les snippets de câblage ; moi
j_intègre Makefile + config/targets/*.mk (évite les conflits) et commite 1 slice/commit :

- **xmodem** (0f7c51d) : moteur réception XMODEM/CRC-16, perso série /SAMD21 USART. 8/8, 3048 B.
- **canopen** (c4e8637) : serveur SDO CiA 302 (download expedited+segmented 0x1F50/1,
  toggle, control 0x1F51/1, Abort 0x80), /SAMC21 CAN. 25/25, 3008 B.
- **usb DFU** (0d40203) : complété UPLOAD (hal_flash_read) + manifestation + DETACH,
  bmAttributes 0x0B→0x0F. 22/22 (12 DNLOAD + 10 neufs).
- **modbus** (b166bc0) : RTU slave, FC 0x10 data / 0x06 ctrl(erase,go) / 0x03 status,
  CRC-16/Modbus local, /SAMD21 USART. 30/30, 3256 B.
- **xcp** (16865ce) : séquence PGM esclave (CONNECT/SET_MTA/PROGRAM_*/RESET),
  /SAMD21 USART. 34/34, 3100 B.

Toujours non supportés (vides) : uds, isotp, mcuboot, hid. Suite host : 12 suites vertes.
Pattern réutilisé : lib frame-oriented (init/feed(req->resp)/complete) calquée sur canopen.h.

### 2026-06-27 — suite protocoles + ports MCU

- mcuboot : agent stoppé à 98% budget (#) puis **repris** (SendMessage) → terminé.
  Boot vérifié SHA-256 (header 0x96f3b83d + TLV 0x10), 10/10, 2420 B. Commit c73de42.
- usb-hid : dernier protocole placeholder. Firmware via HID Output reports (SET_REPORT),
  78/78, 2752 B. Commit 1c75611. → **tous les protocoles prévus sont faits**.
- « que reste-il sur MCU MCHP ? » → réponse : PIC32CK/CZ (M33, vides), SAML11 (M23, partiel),
  PIC32MX (MIPS, bloqué xc32). Le reste du portefeuille Microchip est buildé (95 cibles).
- « implement SAML11 et PIC32CK dans 2 agents quand tu peux, et met à jour les md » :
  2 agents lancés (ports MCU complets, gabarit samc21/same51 ; M23 / M33). todo.md mis à jour
  (USB stack CDC/MSC/HID/DFU + xmodem/canopen/dfu/modbus/xcp/uds/mcuboot = done ; SAML11/PIC32CK [~]).
  supported-mcus.md à régénérer (scripts/gen_supported_mcus.sh) au retour des agents.

- "analyse le path pour trouver xc32" : xc32 PAS dans PATH mais installe sous
  /opt/microchip/xc32/v5.10/bin/xc32-gcc (v5.10). Repo l'invoque par chemin absolu
  (scripts/build_xc_pic32.sh). => PIC32MX non bloque (correction de l'affirmation precedente).
- SAML11 termine (agent) : M23, blhex 3932 B / arduino 3432 B, commit b3af4d2.
- "tu lanceras un agent pour PIC32MX" : port ecrit mais JAMAIS compile (sous-agent gate
  permission a l'epoque). Agent lance pour le 1er build reel via build_xc_pic32.sh + taille reelle.
- PIC32CK (M33) toujours en cours (agent). md mis a jour (todo: SAML11 [x], PIC32MX note).
