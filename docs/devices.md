# Clock and controls on TI-92 Plus and Voyage 200

The calculator backend in [devices.S](../sdk/devices.S) targets AMS 2.00+
with the default interrupts running. These assumptions come from the
[pinned GCC4TI sources](https://github.com/debrouxl/gcc4ti/tree/f9d6c34671982fa9c4204c10998c57aad05d4b18/trunk/tigcc)
under `trunk/tigcc`. Both models still need validation in TiEmu and on hardware.

## Clock

Check `clock_available()` before calling `ticks()`. The former checks the
ROM table length at offset −4 from the pointer at 0xc8. The latter reads
the 32-bit counter pointed to by entry 0x4fc in one instruction. AMS
increments FiftyMsecTick on auto-interrupt 5 at approximately 20 Hz. A
second of game time is 20 increments, so changes to the hardware timer
rate affect speed. Use unsigned differences for elapsed time across wrap.
No timer slots or interrupt vectors are allocated.

See `archive/getappid.s` for the table length convention and
`doc/System/Include/system.h/{FiftyMsecTick,OSRegisterTimer}.hsf` for
availability and rate.

## Matrix scans

`keys()` returns all mapped keys currently down. These are matrix positions,
independent of AMS character codes or modifier keys. The two targets share
the keypad mapping in `include/C/compat.h` (PSEUDO_CONST_KBD and RR_*).

| Row | Column bit → button |
| --- | --- |
| 0 | 4 → Left, 5 → Up, 6 → Right, 7 → Down |
| 4 | 0 → Space |
| 6 | 7 → P, 6 → Enter |
| 8 | 6 → Esc |
| 9 | 1 → Enter |

Each scan selects one row at a time by writing an active-low word to
0x600018, waits 25 DBRA iterations, then samples active-low columns at
0x60001b. It saves and restores the row selection and uses OSSetSR (0x29c)
to mask interrupts only during the scan to avoid contention with AMS.
Repeated scans leave interrupts enabled between calls under normal AMS
conditions. Matrix ghosting is possible with three or more keys held.
AMS can still update status indicators and enqueue keys during play.
Call `keys_cleanup()` on exit. It waits for **all mapped keys** to be
released, then discards queued keystrokes via GKeyFlush (0x180).
Keep the program in RAM because that call can process AMS events.

See `archive/rowread.s`, `doc/System/Include/kbd.h/{_rowread,GKeyFlush}.hsf`
and `doc/System/Include/system.h/OSSetSR.hsf`.

## Validation boundary

[Unicorn tests](../tests/test_devices.py) simulate the ports and ROM calls,
check the missing-clock path, simultaneous keys, mask restoration and queue
cleanup, then exercise the linked game through movement, drop, exit and LCD
restoration. They cannot establish real clock rate, keyboard settling time,
port readback or interrupt behavior. On each model, record the AMS version,
check the counter against elapsed seconds, hold Left while tapping Up, test
both Enter positions and release Esc on exit. Check for stray queued input
and verify the restored AMS screen and keyboard.
