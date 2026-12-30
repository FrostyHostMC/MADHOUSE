/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The two ways of calling, one into the other. Each entry comes from a small stub that leaves its data in r11. */
#ifdef __ELF__
.section .note.GNU-stack,"",@progbits
#endif
.intel_syntax noprefix
.text
/* a plugin calls the game: Windows way in, console way out */
.globl pe_x_out
.balign 16
pe_x_out:
  push rbp
  mov rbp,rsp
  push rdi
  push rsi
  sub rsp,240
  .irp i,6,7,8,9,10,11,12,13,14,15
  movups [rsp+80+(\i-6)*16],xmm\i
  .endr
  mov [rsp],rcx
  mov [rsp+8],rdx
  mov [rsp+16],r8
  mov [rsp+24],r9
  movsd [rsp+32],xmm0
  movsd [rsp+40],xmm1
  movsd [rsp+48],xmm2
  movsd [rsp+56],xmm3
  mov rdi,r11
  mov rsi,rsp
  lea rdx,[rbp+48]
  cld
  call pe_out
  mov rax,[rsp]
  movups xmm0,[rsp+16]
  .irp i,6,7,8,9,10,11,12,13,14,15
  movups xmm\i,[rsp+80+(\i-6)*16]
  .endr
  add rsp,240
  pop rsi
  pop rdi
  pop rbp
  ret
/* the game calls a plugin */
.globl pe_x_in
.balign 16
pe_x_in:
  push rbp
  mov rbp,rsp
  sub rsp,128
  mov [rsp],rdi
  mov [rsp+8],rsi
  mov [rsp+16],rdx
  mov [rsp+24],rcx
  mov [rsp+32],r8
  mov [rsp+40],r9
  .irp i,0,1,2,3,4,5,6,7
  movsd [rsp+48+\i*8],xmm\i
  .endr
  mov rdi,r11
  mov rsi,rsp
  lea rdx,[rbp+16]
  call pe_in
  mov rax,[rsp]
  mov rdx,[rsp+8]
  movups xmm0,[rsp+16]
  leave
  ret
/* pe_sysv(fn, gp[6], fp[8], st, nst, ret[4]) */
.globl pe_sysv
.balign 16
pe_sysv:
  push rbp
  mov rbp,rsp
  push rbx
  push r12
  mov rbx,r9
  mov r11,rdi
  mov r10,rsi
  lea rax,[r8*8+15]
  and rax,-16
  sub rsp,rax
  xor eax,eax
1: cmp rax,r8
  jae 2f
  mov r12,[rcx+rax*8]
  mov [rsp+rax*8],r12
  inc rax
  jmp 1b
2:
  .irp i,0,1,2,3,4,5,6,7
  movsd xmm\i,[rdx+\i*8]
  .endr
  mov rdi,[r10]
  mov rsi,[r10+8]
  mov rdx,[r10+16]
  mov rcx,[r10+24]
  mov r8,[r10+32]
  mov r9,[r10+40]
  mov eax,8
  call r11
  mov [rbx],rax
  mov [rbx+8],rdx
  movups [rbx+16],xmm0
  lea rsp,[rbp-16]
  pop r12
  pop rbx
  pop rbp
  ret
/* pe_msc(fn, slots[12], ret[4]) */
.globl pe_msc
.balign 16
pe_msc:
  push rbp
  mov rbp,rsp
  push rbx
  sub rsp,104
  mov rbx,rdx
  mov rax,rdi
  mov r10,rsi
  .irp i,4,5,6,7,8,9,10,11
  mov r11,[r10+\i*8]
  mov [rsp+\i*8],r11
  .endr
  mov rcx,[r10]
  mov rdx,[r10+8]
  mov r8,[r10+16]
  mov r9,[r10+24]
  movq xmm0,rcx
  movq xmm1,rdx
  movq xmm2,r8
  movq xmm3,r9
  call rax
  mov [rbx],rax
  mov [rbx+8],rdx
  movups [rbx+16],xmm0
  add rsp,104
  pop rbx
  pop rbp
  ret
/* plugins built with call checks ask here before every call through a pointer; rax: where to */
.globl pe_x_guard
.balign 16
pe_x_guard:
  mov r11,rax
  sub r11,[rip+pe_game_at]
  cmp r11,[rip+pe_game_n]
  jb 1f
  jmp rax
1: push rcx
  push rdx
  push r8
  push r9
  push rdi
  push rsi
  sub rsp,72
  movsd [rsp],xmm0
  movsd [rsp+8],xmm1
  movsd [rsp+16],xmm2
  movsd [rsp+24],xmm3
  mov rdi,rax
  call pe_bridge
  movsd xmm0,[rsp]
  movsd xmm1,[rsp+8]
  movsd xmm2,[rsp+16]
  movsd xmm3,[rsp+24]
  add rsp,72
  pop rsi
  pop rdi
  pop r9
  pop r8
  pop rdx
  pop rcx
  jmp rax
.globl pe_x_ret
pe_x_ret:
  ret
/* a place that must fault, to learn how this system hands over the registers */
.globl pe_x_probe,pe_x_probe_at
.balign 16
pe_x_probe:
  push rbp
  push rbx
  push r12
  push r13
  push r14
  push r15
  push rsi
  mov [rdx],rsp
  .irp i,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
  movups xmm\i,[rdi+136+16*\i]
  .endr
  mov rax,[rdi]
  mov rcx,[rdi+8]
  mov rdx,[rdi+16]
  mov rbx,[rdi+24]
  mov rbp,[rdi+40]
  mov rsi,[rdi+48]
  .irp i,8,9,10,11,12,13,14,15
  mov r\i,[rdi+8*\i]
  .endr
  mov rdi,[rdi+56]
pe_x_probe_at:
  hlt
  pop rsi
  pop r15
  pop r14
  pop r13
  pop r12
  pop rbx
  pop rbp
  ret
/* registers for exceptions; from VIModLoader (flashierpeak, GPL-3.0), port/pe/except_x64.S */
    .macro capture extra
    mov [r11 + 0x78], rax
    mov [r11 + 0x80], rcx
    mov [r11 + 0x88], rdx
    mov [r11 + 0x90], rbx
    lea rax, [rsp + \extra + 8]
    mov [r11 + 0x98], rax
    mov [r11 + 0xa0], rbp
    mov [r11 + 0xa8], rsi
    mov [r11 + 0xb0], rdi
    mov [r11 + 0xb8], r8
    mov [r11 + 0xc0], r9
    mov [r11 + 0xc8], r10
    mov [r11 + 0xd8], r12
    mov [r11 + 0xe0], r13
    mov [r11 + 0xe8], r14
    mov [r11 + 0xf0], r15
    mov rax, [rsp + \extra]
    mov [r11 + 0xf8], rax
    mov dword ptr [r11 + 0x30], 0x10000b
    stmxcsr [r11 + 0x34]
    .irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    movups [r11 + 0x1a0 + 16 * \i], xmm\i
    .endr
    .endm

    .globl pe_x_capture
pe_x_capture:
    mov r11, rcx
    capture 0
    ret

    .set ROOM, 1232 + 8
    .macro raise name, target
    .globl \name
\name:
    sub rsp, ROOM
    mov r11, rsp
    capture ROOM
    mov rdi, rcx
    mov rsi, rdx
    mov rdx, r8
    mov rcx, r9
    mov r8, rsp
    call \target
    ud2
    .endm
    raise pe_x_throw, pe_on_throw
    raise pe_x_raise, pe_on_raise
    raise pe_x_unwind, pe_on_unwind

    .globl pe_x_resume
pe_x_resume:
    .irp i, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    movups xmm\i, [rdi + 0x1a0 + 16 * \i]
    .endr
    mov rcx, [rdi + 0x98]
    mov rax, [rdi + 0xf8]
    mov [rcx - 8], rax
    mov rax, [rdi + 0x80]
    mov [rcx - 16], rax
    mov rax, [rdi + 0xb0]
    mov [rcx - 24], rax
    lea rsp, [rcx - 24]
    mov rax, [rdi + 0x78]
    mov rdx, [rdi + 0x88]
    mov rbx, [rdi + 0x90]
    mov rbp, [rdi + 0xa0]
    mov rsi, [rdi + 0xa8]
    mov r8, [rdi + 0xb8]
    mov r9, [rdi + 0xc0]
    mov r10, [rdi + 0xc8]
    mov r11, [rdi + 0xd0]
    mov r12, [rdi + 0xd8]
    mov r13, [rdi + 0xe0]
    mov r14, [rdi + 0xe8]
    mov r15, [rdi + 0xf0]
    pop rdi
    pop rcx
    ret

    .globl pe_x_catch, pe_x_catch_back
pe_x_catch:
    push rcx
    sub rsp, 32
    mov rax, rdi
    mov rcx, rsi
    call rax
pe_x_catch_back:
    add rsp, 40
    ret

/* setjmp and longjmp the way Microsoft lays them out: rcx = where, rdx = frame / value */
    .globl pe_x_setjmp, pe_x_longjmp
pe_x_setjmp:
    mov qword ptr [rcx], 0
    mov [rcx + 8], rbx
    lea rax, [rsp + 8]
    mov [rcx + 16], rax
    mov [rcx + 24], rbp
    mov [rcx + 32], rsi
    mov [rcx + 40], rdi
    mov [rcx + 48], r12
    mov [rcx + 56], r13
    mov [rcx + 64], r14
    mov [rcx + 72], r15
    mov rax, [rsp]
    mov [rcx + 80], rax
    stmxcsr [rcx + 88]
    fnstcw [rcx + 92]
    .irp i, 6,7,8,9,10,11,12,13,14,15
    movups [rcx + 96 + 16 * (\i - 6)], xmm\i
    .endr
    xor eax, eax
    ret
pe_x_longjmp:
    mov eax, edx
    test eax, eax
    jnz 1f
    inc eax
1:  .irp i, 6,7,8,9,10,11,12,13,14,15
    movups xmm\i, [rcx + 96 + 16 * (\i - 6)]
    .endr
    ldmxcsr [rcx + 88]
    mov rbx, [rcx + 8]
    mov rbp, [rcx + 24]
    mov rsi, [rcx + 32]
    mov rdi, [rcx + 40]
    mov r12, [rcx + 48]
    mov r13, [rcx + 56]
    mov r14, [rcx + 64]
    mov r15, [rcx + 72]
    mov rsp, [rcx + 16]
    jmp [rcx + 80]
