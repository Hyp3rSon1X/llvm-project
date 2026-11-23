//===- CompilationCancellation.cpp - Stop code generation -----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Fork-only (swifthost); see llvm/IR/CompilationCancellation.h.
//
//===----------------------------------------------------------------------===//

#include "llvm/IR/CompilationCancellation.h"
#include "LLVMContextImpl.h"

using namespace llvm;

void llvm::setCancellationFlag(LLVMContext &Ctx,
                               const std::atomic<bool> *Flag) {
  Ctx.pImpl->CancellationFlag = Flag;
}

bool llvm::isCancellationRequested(const LLVMContext &Ctx) {
  const std::atomic<bool> *Flag = Ctx.pImpl->CancellationFlag;
  return Flag && Flag->load(std::memory_order_relaxed);
}
