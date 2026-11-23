//===- llvm/IR/CompilationCancellation.h - Stop code generation -*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Fork-only (swifthost): lets a client stop the legacy pass manager, and so
/// code generation, part-way. A client that runs several compilations in one
/// process attaches its own flag to the LLVMContext of each one. Once the flag
/// is set, the legacy pass manager runs no further pass on any function or
/// module of that context, a few long passes stop inside their main loops, and
/// AsmPrinter emits nothing at finalization (it only releases its state). The
/// output of a stopped run is incomplete and must be discarded; the pass
/// manager can be destroyed normally and frees everything it holds.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_IR_COMPILATIONCANCELLATION_H
#define LLVM_IR_COMPILATIONCANCELLATION_H

#include "llvm/Support/Compiler.h"
#include <atomic>

namespace llvm {

class LLVMContext;

/// Attaches \p Flag (or detaches, with nullptr) to \p Ctx. The flag must
/// outlive its attachment. Not thread-safe with respect to passes running in
/// \p Ctx; attach before running them.
LLVM_ABI void setCancellationFlag(LLVMContext &Ctx,
                                  const std::atomic<bool> *Flag);

/// Whether the flag attached to \p Ctx is set.
LLVM_ABI bool isCancellationRequested(const LLVMContext &Ctx);

/// Attaches a flag for the lifetime of the scope.
class CancellationScope {
  LLVMContext &Ctx;

public:
  CancellationScope(LLVMContext &Ctx, const std::atomic<bool> *Flag)
      : Ctx(Ctx) {
    setCancellationFlag(Ctx, Flag);
  }
  ~CancellationScope() { setCancellationFlag(Ctx, nullptr); }
  CancellationScope(const CancellationScope &) = delete;
  CancellationScope &operator=(const CancellationScope &) = delete;
};

} // namespace llvm

#endif // LLVM_IR_COMPILATIONCANCELLATION_H
