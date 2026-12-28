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
