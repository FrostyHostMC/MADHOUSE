/* Fixed entry stubs. No code is generated at run time and no game code is patched. */
#ifdef __ELF__
.section .note.GNU-stack,"",@progbits
#endif
.text
/* hook_thunks[n]: a script-visible function was called -> hook_entry(ctx,frame,result,n) */
.globl hook_thunks
.balign 16
hook_thunks:
.set i,0
.rept 512
.balign 16
  movl $i,%ecx
  jmp hook_entry
.set i,i+1
.endr
/* slot_thunks[n]: virtual n of a watched object. Keeps every argument, then carries on to the original. */
.globl slot_thunks
.balign 16
slot_thunks:
.set i,0
.rept 512
.balign 16
  pushq $i
  jmp slot_common
.set i,i+1
.endr
.balign 16
slot_common:
  pushq %rax
  pushq %rdi
  pushq %rsi
  pushq %rdx
  pushq %rcx
  pushq %r8
  pushq %r9
  subq $136,%rsp
  movups %xmm0,(%rsp)
  movups %xmm1,16(%rsp)
  movups %xmm2,32(%rsp)
  movups %xmm3,48(%rsp)
  movups %xmm4,64(%rsp)
  movups %xmm5,80(%rsp)
  movups %xmm6,96(%rsp)
  movups %xmm7,112(%rsp)
  movq 192(%rsp),%rdi
  call slot_entry
  movq %rax,192(%rsp)
  movups (%rsp),%xmm0
  movups 16(%rsp),%xmm1
  movups 32(%rsp),%xmm2
  movups 48(%rsp),%xmm3
  movups 64(%rsp),%xmm4
  movups 80(%rsp),%xmm5
  movups 96(%rsp),%xmm6
  movups 112(%rsp),%xmm7
  addq $136,%rsp
  popq %r9
  popq %r8
  popq %rcx
  popq %rdx
  popq %rsi
  popq %rdi
  popq %rax
  ret
/* il_thunks[n]: a method of a Unity game that a mod stands in front of. il_enter does the work; then either the original carries
 * on with no trace of us on the stack (so the game's own exceptions pass), or its answer is handed back. */
.globl il_thunks
.balign 16
il_thunks:
.set i,0
.rept 512
.balign 16
  pushq $i
  jmp il_common
.set i,i+1
.endr
.balign 16
il_common:
  pushq %rbp
  movq %rsp,%rbp
  pushq %rbx
  subq $232,%rsp
  andq $-16,%rsp
  movq %rsp,%rbx
  movq %rdi,(%rbx)
  movq %rsi,8(%rbx)
  movq %rdx,16(%rbx)
  movq %rcx,24(%rbx)
  movq %r8,32(%rbx)
  movq %r9,40(%rbx)
  movups %xmm0,48(%rbx)
  movups %xmm1,64(%rbx)
  movups %xmm2,80(%rbx)
  movups %xmm3,96(%rbx)
  movups %xmm4,112(%rbx)
  movups %xmm5,128(%rbx)
  movups %xmm6,144(%rbx)
  movups %xmm7,160(%rbx)
  movq 8(%rbp),%rdi
  movq %rbx,%rsi
  leaq 24(%rbp),%rdx
  call il_enter
  testq %rax,%rax
  jz 1f
  movq %rax,%r11
  movq (%rbx),%rdi
  movq 8(%rbx),%rsi
  movq 16(%rbx),%rdx
  movq 24(%rbx),%rcx
  movq 32(%rbx),%r8
  movq 40(%rbx),%r9
  movups 48(%rbx),%xmm0
  movups 64(%rbx),%xmm1
  movups 80(%rbx),%xmm2
  movups 96(%rbx),%xmm3
  movups 112(%rbx),%xmm4
  movups 128(%rbx),%xmm5
  movups 144(%rbx),%xmm6
  movups 160(%rbx),%xmm7
  movq -8(%rbp),%rbx
  leave
  addq $8,%rsp
  jmpq *%r11
1:
  movq 176(%rbx),%rax
  movq 184(%rbx),%rdx
  movups 192(%rbx),%xmm0
  movups 208(%rbx),%xmm1
  movq -8(%rbp),%rbx
  leave
  addq $8,%rsp
  ret
/* room for the moved starts of patched methods */
.globl il_space
.balign 128
il_space:
.fill 512*128,1,0xCC
/* u4_thunks[n]: function n under watch for one call. Keeps every argument, then carries on to the original. */
.globl u4_thunks
.balign 16
u4_thunks:
.set i,0
.rept 64
.balign 16
  pushq $i
  jmp u4_common
.set i,i+1
.endr
.balign 16
u4_common:
  pushq %rax
  pushq %rdi
  pushq %rsi
  pushq %rdx
  pushq %rcx
  pushq %r8
  pushq %r9
  subq $136,%rsp
  movups %xmm0,(%rsp)
  movups %xmm1,16(%rsp)
  movups %xmm2,32(%rsp)
  movups %xmm3,48(%rsp)
  movups %xmm4,64(%rsp)
  movups %xmm5,80(%rsp)
  movups %xmm6,96(%rsp)
  movups %xmm7,112(%rsp)
  movq 192(%rsp),%rdi
  movq %rsp,%rsi
  call u4_entry
  movq %rax,192(%rsp)
  movups (%rsp),%xmm0
  movups 16(%rsp),%xmm1
  movups 32(%rsp),%xmm2
  movups 48(%rsp),%xmm3
  movups 64(%rsp),%xmm4
  movups 80(%rsp),%xmm5
  movups 96(%rsp),%xmm6
  movups 112(%rsp),%xmm7
  addq $136,%rsp
  popq %r9
  popq %r8
  popq %rcx
  popq %rdx
  popq %rsi
  popq %rdi
  popq %rax
  ret
