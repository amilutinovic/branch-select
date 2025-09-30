; ModuleID = 'test.c'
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
  %y = phi i32 [ %y_then, %then ], [ %y_else, %else ]
  ret i32 %y
}

define dso_local i32 @main() {
entry:
  %a = alloca i32
  store i32 10, i32* %a
  %a_val = load i32, i32* %a
  %b = call i32 @test(i32 %a_val)
  ret i32 %b
}
