.text
.globl _nostub,_ti92plus,_v200,_main
_nostub:
_ti92plus:
_v200:
_main:
 move.l #41,-(%sp)
 jsr addone
 addq.l #4,%sp
 rts
