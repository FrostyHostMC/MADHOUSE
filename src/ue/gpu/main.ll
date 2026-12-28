target triple = "amdgcn-mesa-mesa3d"
declare <4 x float> @llvm.amdgcn.image.load.2d.v4f32.i32(i32 immarg, i32, i32, <8 x i32>, i32 immarg, i32 immarg)
declare void @llvm.amdgcn.image.store.2d.v4f32.i32(<4 x float>, i32 immarg, i32, i32, <8 x i32>, i32 immarg, i32 immarg)
declare <4 x float> @shade(ptr addrspace(4), i32, i32, <4 x float>)
define amdgpu_cs void @fx_main(ptr addrspace(4) inreg %d, i32 inreg %gx, i32 inreg %gy, i32 %lx, i32 %ly) #0 {
  %t = load <8 x i32>, ptr addrspace(4) %d, align 16
  %wp = getelementptr i8, ptr addrspace(4) %d, i64 64
  %w = load i32, ptr addrspace(4) %wp, align 4
  %hp = getelementptr i8, ptr addrspace(4) %d, i64 68
  %h = load i32, ptr addrspace(4) %hp, align 4
  %x0 = shl i32 %gx, 3
  %x = add i32 %x0, %lx
  %y0 = shl i32 %gy, 3
  %y = add i32 %y0, %ly
  %inx = icmp ult i32 %x, %w
  %iny = icmp ult i32 %y, %h
  %in = and i1 %inx, %iny
  br i1 %in, label %go, label %out
go:
  %c = call <4 x float> @llvm.amdgcn.image.load.2d.v4f32.i32(i32 15, i32 %x, i32 %y, <8 x i32> %t, i32 0, i32 0)
  %r = call <4 x float> @shade(ptr addrspace(4) %d, i32 %x, i32 %y, <4 x float> %c)
  call void @llvm.amdgcn.image.store.2d.v4f32.i32(<4 x float> %r, i32 15, i32 %x, i32 %y, <8 x i32> %t, i32 0, i32 0)
  br label %out
out:
  ret void
}
attributes #0 = { "target-features"="+wavefrontsize64,-wavefrontsize32,+cumode" "denormal-fp-math-f32"="preserve-sign,preserve-sign" }
