| TI-92 Plus and Voyage 200 AMS entry, normal m68k GCC ABI.
.text
.globl _nostub, _ti92plus, _v200, _main
_nostub:
_ti92plus:
_v200:
_main:
    movem.l %d2-%d7/%a2-%a6,-(%sp)

.globl __initialize_bss
__initialize_bss:
    move.l #__ld_bss_size,%d0
    beq.s .Lsave
    lea __ld_bss_start,%a0
.Lzero:
    clr.b (%a0)+
    subq.l #1,%d0
    bne.s .Lzero

| Back up the 240 x 128 monochrome LCD on the stack.
.Lsave:
    lea 0x4c00.w,%a0
    move.w #959,%d1
.Lpush:
    move.l (%a0)+,-(%sp)
    dbra %d1,.Lpush
    jsr main
    lea 0x5b00.w,%a0
    move.w #959,%d1
.Lpop:
    move.l (%sp)+,-(%a0)
    dbra %d1,.Lpop
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

| AMS can clobber D2, a callee-saved register for GCC.
.macro rom_call index
    movea.l 0xc8.w,%a0
    movea.l (4*\index,%a0),%a0
    jsr (%a0)
.endm

.globl screen_clear
screen_clear:
    move.l %d2,-(%sp)
    rom_call 0x19e  | ClrScr
    move.l (%sp)+,%d2
    rts

.globl draw_text
draw_text:
    move.l %d2,-(%sp)
    | Read the low words of GCC's 32-bit argument slots.
    move.w 10(%sp),%d0
    move.w 14(%sp),%d1
    movea.l 16(%sp),%a0
    move.w #1,-(%sp)  | A_NORMAL
    move.l %a0,-(%sp)
    move.w %d1,-(%sp)
    move.w %d0,-(%sp)
    rom_call 0x1a9  | DrawStr
    lea 10(%sp),%sp
    move.l (%sp)+,%d2
    rts

.globl wait_key
wait_key:
    move.l %d2,-(%sp)
    rom_call 0x51  | ngetchx
    move.l (%sp)+,%d2
    rts

| ld-tigcc only defines __ld_bss_start for a nonempty BSS.
.bss
    .space 2

.text
.globl peek_key
peek_key:
    move.l %d2,-(%sp)
    rom_call 0x52  | kbhit
    move.l (%sp)+,%d2
    rts
