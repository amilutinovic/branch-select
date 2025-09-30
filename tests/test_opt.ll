; ModuleID = 'tests/test_phi_manual.ll'
source_filename = "test.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

define dso_local i32 @test(i32 %x) {
entry:
  %cmp = icmp sgt i32 %x, 0
  br i1 %cmp, label %then, label %else

then:                                             ; preds = %entry
  %y_then = add i32 %x, 1
  br label %merge

else:                                             ; preds = %entry
  %y_else = sub i32 %x, 1
  br label %merge

merge:                                            ; preds = %else, %then
  %0 = sub i32 %x, 1
  %1 = add i32 %x, 1
  %branch_to_select = select i1 %cmp, i32 %1, i32 %0
  ret i32 %branch_to_select
}

define dso_local i32 @main() {
entry:
  %a = alloca i32, align 4
  store i32 10, i32* %a, align 4
  %a_val = load i32, i32* %a, align 4
  %b = call i32 @test(i32 %a_val)
  ret i32 %b
}
