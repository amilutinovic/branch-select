; ModuleID = './tests/05_test_mem2reg.ll'
source_filename = "./tests/05_test.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @test5(i32 noundef %0, i32 noundef %1, i32 noundef %2) #0 {
  %4 = icmp ne i32 %2, 0
  br i1 %4, label %5, label %8

5:                                                ; preds = %3
  %6 = add nsw i32 %0, 1
  %7 = add nsw i32 %1, 1
  br label %11

8:                                                ; preds = %3
  %9 = sub nsw i32 %0, 1
  %10 = sub nsw i32 %1, 1
  br label %11

11:                                               ; preds = %8, %5
  %12 = sub nsw i32 %1, 1
  %13 = add nsw i32 %1, 1
  %branch_to_select1 = select i1 %4, i32 %13, i32 %12
  %14 = sub nsw i32 %0, 1
  %15 = add nsw i32 %0, 1
  %branch_to_select = select i1 %4, i32 %15, i32 %14
  %16 = add nsw i32 %branch_to_select, %branch_to_select1
  ret i32 %16
}

attributes #0 = { noinline nounwind uwtable "frame-pointer"="all" "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="x86-64" "target-features"="+cx8,+fxsr,+mmx,+sse,+sse2,+x87" "tune-cpu"="generic" }

!llvm.module.flags = !{!0, !1, !2, !3, !4}
!llvm.ident = !{!5}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{i32 7, !"PIC Level", i32 2}
!2 = !{i32 7, !"PIE Level", i32 2}
!3 = !{i32 7, !"uwtable", i32 1}
!4 = !{i32 7, !"frame-pointer", i32 2}
!5 = !{!"Ubuntu clang version 14.0.0-1ubuntu1.1"}
