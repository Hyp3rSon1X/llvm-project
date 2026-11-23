; RUN: llc < %s -O0 -asm-verbose=false -verify-machineinstrs -wasm-o0-reg-coloring-threshold=1000 | FileCheck %s --check-prefixes=CHECK,UNCOLORED
; RUN: llc < %s -O0 -asm-verbose=false -verify-machineinstrs -wasm-o0-reg-coloring-threshold=7 | FileCheck %s --check-prefixes=CHECK,T7
; RUN: llc < %s -O0 -asm-verbose=false -verify-machineinstrs -wasm-o0-reg-coloring-threshold=1 | FileCheck %s --check-prefixes=CHECK,COLORED

; Fork-only (swifthost, SC-0046): at -O0, WebAssemblyRegColoring colors only
; the functions whose params and locals would need more than
; -wasm-o0-reg-coloring-threshold 32-bit cells (i64 and f64 count twice).

target triple = "wasm32-unknown-unknown"

; Each %xN is used twice, so it is not stackified and needs a local; the live
; ranges do not overlap (nor with the param's), so coloring puts them all in
; local 0.

; 1 i32 param + 3 i32 locals = 4 cells: colored only with a threshold below 4.

; CHECK-LABEL: chain32:
; CHECK-NEXT:  .functype chain32 (i32) -> (i32)
; UNCOLORED-NEXT: .local i32, i32, i32
; T7-NEXT:     .local i32, i32, i32
; COLORED-NOT: .local
; CHECK-NEXT:  local.get 0
; CHECK-NEXT:  i32.const 1
; CHECK-NEXT:  i32.add
; UNCOLORED-NEXT: local.set 1
; UNCOLORED-NEXT: local.get 1
; UNCOLORED-NEXT: local.get 1
; T7-NEXT:     local.set 1
; T7-NEXT:     local.get 1
; T7-NEXT:     local.get 1
; COLORED-NEXT: local.set 0
; COLORED-NEXT: local.get 0
; COLORED-NEXT: local.get 0
; CHECK-NEXT:  i32.mul
; CHECK:       end_function
define i32 @chain32(i32 %a) {
  %x0 = add i32 %a, 1
  %y0 = mul i32 %x0, %x0
  %x1 = add i32 %y0, 2
  %y1 = mul i32 %x1, %x1
  %x2 = add i32 %y1, 3
  %y2 = mul i32 %x2, %x2
  ret i32 %y2
}

; 1 i64 param + 3 i64 locals = 8 cells: above 7, colored.
; CHECK-LABEL: chain64:
; CHECK-NEXT:  .functype chain64 (i64) -> (i64)
; UNCOLORED-NEXT: .local i64, i64, i64
; T7-NOT:      .local
; COLORED-NOT: .local
; CHECK-NEXT:  local.get 0
; CHECK-NEXT:  i64.const 1
; CHECK-NEXT:  i64.add
; UNCOLORED-NEXT: local.set 1
; UNCOLORED-NEXT: local.get 1
; UNCOLORED-NEXT: local.get 1
; T7-NEXT:     local.set 0
; T7-NEXT:     local.get 0
; T7-NEXT:     local.get 0
; COLORED-NEXT: local.set 0
; COLORED-NEXT: local.get 0
; COLORED-NEXT: local.get 0
; CHECK-NEXT:  i64.mul
; CHECK:       end_function
define i64 @chain64(i64 %a) {
  %x0 = add i64 %a, 1
  %y0 = mul i64 %x0, %x0
  %x1 = add i64 %y0, 2
  %y1 = mul i64 %x1, %x1
  %x2 = add i64 %y1, 3
  %y2 = mul i64 %x2, %x2
  ret i64 %y2
}
