#define STEP 1
.text
.globl add_one
add_one:
    move.l 4(%sp),%d0
    addq.l #STEP,%d0
    rts
