@ Ponte entre blocos recompilados e C. r11=estado r10=orcamento r9=ram; r3-r8,r12 = R0,R1,R2,R3,R4,R14,R15(ponteiro)
    .syntax unified
    .arm
    .section .itcm,"ax",%progbits
    .align 4
.macro G n
    .global \n
    .type \n,%function
\n:
.endm
G m_rd32
    eor r0,r0,#0x02000000
G g_rd32
    eor r1,r0,#0x06000000
    tst r1,#0xdf000000
    bne c_rd32
    mov r1,r0,lsl #8
    ldr r2,[r11,#100]
    mov r1,r1,lsr #20
    ldr r2,[r2,r1,lsl #2]
    cmp r2,#0
    beq c_rd32
    mov r1,r0,lsl #20
    ldr r0,[r2,r1,lsr #20]
    bx lr
G m_rd16
    eor r0,r0,#0x02000000
    eor r0,r0,#2
G g_rd16
    eor r1,r0,#0x06000000
    tst r1,#0xdf000000
    bne c_rd16
    mov r1,r0,lsl #8
    ldr r2,[r11,#100]
    mov r1,r1,lsr #20
    ldr r2,[r2,r1,lsl #2]
    cmp r2,#0
    beq c_rd16
    mov r1,r0,lsl #20
    eor r1,r1,#0x200000
    add r2,r2,r1,lsr #20
    ldrsh r0,[r2]
    bx lr
G m_rd8
    eor r0,r0,#0x02000000
    eor r0,r0,#3
G g_rd8
    eor r1,r0,#0x06000000
    tst r1,#0xdf000000
    bne c_rd8
    mov r1,r0,lsl #8
    ldr r2,[r11,#100]
    mov r1,r1,lsr #20
    ldr r2,[r2,r1,lsl #2]
    cmp r2,#0
    beq c_rd8
    mov r1,r0,lsl #20
    eor r1,r1,#0x300000
    add r2,r2,r1,lsr #20
    ldrsb r0,[r2]
    bx lr
.macro CALL n f
G \n
    str r10,[r11,#96]
    push {r3,r12,lr}
    sub sp,sp,#4
    bl \f
    add sp,sp,#4
    pop {r3,r12,lr}
    ldr r10,[r11,#96]
    bx lr
.endm
    CALL c_rd32 a_rd32
    CALL c_rd16 a_rd16
    CALL c_rd8 a_rd8
G m_wr32
    eor r0,r0,#0x02000000
    CALL c_wr32 a_wr32
G m_wr16
    eor r0,r0,#0x02000000
    eor r0,r0,#2
    CALL c_wr16 a_wr16
G m_wr8
    eor r0,r0,#0x02000000
    eor r0,r0,#3
    CALL c_wr8 a_wr8
@ passo de divisao: r0=Rn r1=Rm -> r0; T e Q atualizados
G h_div1
    push {r3,r4,lr}
    ldr r2,[r11,#64]
    ldr r3,[r11,#68]
    mov r4,r0,lsr #31
    add r0,r3,r0,lsl #1
    eor r3,r2,r2,lsr #1
    tst r3,#0x100
    bne 1f
    subs r0,r0,r1
    movcc r3,#1
    movcs r3,#0
    b 2f
1:  adds r0,r0,r1
    movcs r3,#1
    movcc r3,#0
2:  eor r4,r4,r3
    mov r1,r2,lsr #9
    and r1,r1,#1
    eor r1,r1,r4
    bic r2,r2,#0x100
    orr r2,r2,r1,lsl #8
    str r2,[r11,#64]
    eor r4,r4,#1
    str r4,[r11,#68]
    pop {r3,r4,pc}
G x_ind
    ldr r1,[r11,#112]
    mov r2,r0,lsl #17
    mov r2,r2,lsr #18
    add r1,r1,r2,lsl #3
    ldr r2,[r1]
    cmp r2,r0
    ldreq pc,[r1,#4]
G x_exitr
    mov r1,#0
    b 3f
G x_exit
    ldr r0,[lr]
    mov r1,#0
    b 3f
G x_starve
    mov r0,lr
    mov r1,#1
3:  str r0,[r11,#92]
    str r1,[r11,#116]
    str r10,[r11,#96]
    bl 4f
    pop {r4-r11,pc}
@ grava registradores mapeados
4:  str r3,[r11,#0]
    str r4,[r11,#4]
    str r5,[r11,#8]
    str r6,[r11,#12]
    str r7,[r11,#16]
    str r8,[r11,#56]
    ldr r0,[r11,#120]
    sub r0,r12,r0
    str r0,[r11,#60]
    ldr r0,[r11,#64]
    ldr r1,[r11,#68]
    bic r0,r0,#1
    orr r0,r0,r1
    str r0,[r11,#64]
    bx lr
5:  ldr r0,[r11,#64]
    and r1,r0,#1
    bic r0,r0,#1
    str r1,[r11,#68]
    str r0,[r11,#64]
    ldr r0,[r11,#120]
    ldr r12,[r11,#60]
    add r12,r12,r0
    ldr r3,[r11,#0]
    ldr r4,[r11,#4]
    ldr r5,[r11,#8]
    ldr r6,[r11,#12]
    ldr r7,[r11,#16]
    ldr r8,[r11,#56]
    ldr r10,[r11,#96]
    bx lr
@ void x_enter(u32 codigo_arm, void* estado, u8* ram)
G x_enter
    push {r4-r11,lr}
    sub sp,sp,#4
    mov r11,r1
    mov r9,r2
    str r0,[r11,#108]
    add sp,sp,#4
    bl 5b
    ldr pc,[r11,#108]
@ laco de copia: r0=qual r1=custo da iteracao
G h_idm
    push {r0,r1,r2,lr}
    bl 4b
    str r10,[r11,#96]
    ldr r0,[sp]
    ldr r1,[sp,#4]
    bl a_idm
    bl 5b
    pop {r0,r1,r2,pc}
@ instrucao rara: executa no interpretador
G h_exec
    push {r0,r1,r2,lr}
    bl 4b
    str r10,[r11,#96]
    ldr r0,[sp]
    ldr r1,[sp,#4]
    bl a_exec
    bl 5b
    pop {r0,r1,r2,pc}
