target triple = "amdgcn-mesa-mesa3d"
declare <4 x float> @llvm.amdgcn.image.load.2d.v4f32.i32(i32 immarg, i32, i32, <8 x i32>, i32 immarg, i32 immarg)
declare void @llvm.amdgcn.image.store.2d.v4f32.i32(<4 x float>, i32 immarg, i32, i32, <8 x i32>, i32 immarg, i32 immarg)
declare <4 x float> @shade(ptr addrspace(4), i32, i32, <4 x float>)
declare <4 x float> @fx_read(ptr addrspace(4), i32, i32)
declare void @fx_write(ptr addrspace(4), i32, i32, <4 x float>)
define amdgpu_cs void @fx_main(ptr addrspace(4) inreg %d, i32 inreg %gx, i32 inreg %gy, i32 %lx, i32 %ly) #0 {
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
  %sp = getelementptr i8, ptr addrspace(4) %d, i64 104
  %s = load i32, ptr addrspace(4) %sp, align 4
  %si = icmp eq i32 %s, 0
  br i1 %si, label %img, label %buf
img:
  %t = load <8 x i32>, ptr addrspace(4) %d, align 16
  %c1 = call <4 x float> @llvm.amdgcn.image.load.2d.v4f32.i32(i32 15, i32 %x, i32 %y, <8 x i32> %t, i32 0, i32 0)
  br label %run
buf:
  %c2 = call <4 x float> @fx_read(ptr addrspace(4) %d, i32 %x, i32 %y)
  br label %run
run:
  %c = phi <4 x float> [ %c1, %img ], [ %c2, %buf ]
  %r = call <4 x float> @shade(ptr addrspace(4) %d, i32 %x, i32 %y, <4 x float> %c)
  %dp = getelementptr i8, ptr addrspace(4) %d, i64 108
  %do = load i32, ptr addrspace(4) %dp, align 4
  %di = icmp eq i32 %do, 0
  br i1 %di, label %oimg, label %obuf
oimg:
  %t2 = load <8 x i32>, ptr addrspace(4) %d, align 16
  call void @llvm.amdgcn.image.store.2d.v4f32.i32(<4 x float> %r, i32 15, i32 %x, i32 %y, <8 x i32> %t2, i32 0, i32 0)
  br label %out
obuf:
  call void @fx_write(ptr addrspace(4) %d, i32 %x, i32 %y, <4 x float> %r)
  br label %out
out:
  ret void
}
attributes #0 = { "target-features"="+wavefrontsize64,-wavefrontsize32,+cumode" "denormal-fp-math-f32"="preserve-sign,preserve-sign" }
