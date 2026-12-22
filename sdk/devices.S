| TI-92 Plus and Voyage 200 on AMS 2.00+. See docs/devices.md.
.text
.globl clock_available
clock_available:
    movea.l 0xc8.w,%a0
    moveq #0,%d0
    cmpi.l #0x4fc,-4(%a0)  | number of entries
    bls.s 1f
    addq.l #1,%d0
1:  rts

.globl ticks
ticks:
    movea.l 0xc8.w,%a0
    movea.l (4*0x4fc,%a0),%a0
    move.l (%a0),%d0       | FiftyMsecTick, read in one instruction
    rts

| Select one active-low row. Allow the matrix to settle before reading.
.macro scan row
    move.w #~(1<<\row),(%a0)
    moveq #24,%d1
1:  dbra %d1,1b
    move.b 3(%a0),%d1
.endm

| Output bit indices match KEY_* in play.h.
.macro key col,bit
    btst #\col,%d1
    bne.s 1f
    bset #\bit,%d0
1:
.endm

.globl keys
keys:
    movem.l %d2-%d3,-(%sp)
    movea.l 0xc8.w,%a0
    movea.l (4*0x29c,%a0),%a0
    move.w #0x0700,-(%sp)  | OSSetSR, exclude AMS keyboard scans
    jsr (%a0)
    move.w %d0,(%sp)       | argument to restore previous interrupt mask

    lea 0x600018,%a0
    move.w (%a0),%d3
    moveq #0,%d0
    scan 0
    key 4,0  | Left
    key 6,1  | Right
    key 5,2  | Up
    key 7,3  | Down
    scan 4
    key 0,4  | Space
    scan 6
    key 7,5  | P
    key 6,6  | Enter 2
    scan 8
    key 6,7  | Esc
    scan 9
    key 1,6  | Enter 1
    move.w %d3,(%a0)

    move.l %d0,%d3
    movea.l 0xc8.w,%a0
    movea.l (4*0x29c,%a0),%a0
    jsr (%a0)
    addq.l #2,%sp
    move.l %d3,%d0
    movem.l (%sp)+,%d2-%d3
    rts

.globl keys_cleanup
keys_cleanup:
1:  bsr keys
    tst.w %d0
    bne.s 1b               | wait for release before flushing queued repeats
    move.l %d2,-(%sp)
    movea.l 0xc8.w,%a0
    movea.l (4*0x180,%a0),%a0
    jsr (%a0)              | GKeyFlush
    move.l (%sp)+,%d2
    rts
