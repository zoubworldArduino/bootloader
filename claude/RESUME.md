# RESUME checkpoint — HOLD (restart in 4h)

- **Held at:** 2026-06-22 22:30 CEST. **Resume target:** ~2026-06-23 **02:30 CEST** (+4h).
  Resume-after epoch: **1782174631**. Per Pierre: hold the agent, restart in 4h.
- On resume: check the **64p-4 agent** (SAME53/SAML22) — it was running at hold time.
  If its worktree `.claude/worktrees/agent-a7cedec72dcacf5f0` has staged work, commit
  (zoubata) + merge + verify + clean up; if cut by a limit, finish inline.
- Working tree was CLEAN at hold; everything committed.

## Pin-compatible group integration — queue (from docs/mcu/pinmux/pinout.md)
Done this session: **64p-1** ATxmega (20), **64p-3** classic AVR (9, inline), **64p-5**
dsPIC33AK (8), **48p-1** modern AVR megaAVR-0+Dx (13). In flight at hold: **64p-4**
SAME53/SAML22 (6). **Still queued:** 48p-2 (dsPIC33AK 48-pin — extends src/dspic33ak),
64p-7 (AVR Dx 64-pin — extends src/avr_mega0), 64p-6 (PIC32… verify). 64p-5 already done.

## Agent-launch budget rule (Pierre, this session)
Usage >50% → at most **2** parallel agents; >65% → **1**; else 3 OK. When blocked by the
cap, do the work **inline** rather than relaunch. (Saved to memory: agent-launch-budget-rule.)

## State: ~ many buildable targets across 7 real-compiled ISAs (ARM/AVR/AVR-XMEGA/RISC-V/
AVR32/dsPIC33C+33A/MIPS32/PIC18). All Microchip compilers in FREE mode. Microchip
build paths are separate scripts (XC8/XC16/XC-DSC/XC32 have GCC-incompatible CLIs):
scripts/build_xc_{pic18,dspic,dspic33ak,pic32}.sh. Modern AVR needs avr-gcc 15.1.0 at
/home/pierre/avr8-gnu-toolchain-4.0.0.52-linux/...; AVR32 needs /home/pierre/avr32/install-3.4.2/bin.
Host tests: 38 checks (14+7+17). Author = zoubata only.
