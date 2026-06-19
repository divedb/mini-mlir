# MiniMLIR Roadmap

## Goal

Parse, verify, and run this MLIR code:

```mlir
module {
  func.func @sum_up_to(%n: i32) -> i32 {
    %c0 = arith.constant 0 : i32
    %c1 = arith.constant 1 : i32
    %result = scf.for %i = %c1 to %n step %c1 iter_args(%sum = %c0) -> i32 {
      %new_sum = arith.addi %sum, %i : i32
      scf.yield %new_sum : i32
    }
    return %result : i32
  }

  func.func @main() -> i32 {
    %c10 = arith.constant 10 : i32
    %result = func.call @sum_up_to(%c10) : (i32) -> i32
    vector.print %result : i32
    return %result : i32
  }
}
```

## Current State

| Area | Status |
|------|--------|
| `func.func` custom parser | Working |
| `arith.addi` / `arith.muli` custom parsers | Working |
| `func.return` custom parser | Working |
| `arith.constant` generic format | Working (no custom syntax) |
| `arith.subi` / `arith.divi` / `arith.cmpi` generic format | Working (no custom syntax) |
| `func.call` with callee | Broken — `SymbolRefAttr` can't be parsed |
| `vector.print` | Not implemented |
| `scf.for` / `scf.yield` | Not implemented |
| CF dialect | Exists but not registered in tool |
| Pass infrastructure | Stubs only |

## Implementation Phases

---

### Phase 1 — Add SymbolRefAttr to Attribute Parser

`func.call @callee(...)` requires `SymbolRefAttr` (`@name`) to be parseable in attribute dicts.

**Changes:**
- **`lib/Parser/Parser.cpp`** — `parseAttribute()`: add case for `AtIdent` token → create `SymbolRefAttr`
- **`lib/Dialect/Func/FuncDialect.cpp`** — fix `parseOperation()` for `func.call`: use the `callee` attribute from generic format instead of ignoring it

**Files:** `lib/Parser/Parser.cpp`, `lib/Dialect/Func/FuncDialect.cpp`
**Effort:** ~15 lines, low

---

### Phase 2 — Custom Parser for `arith.constant`

`arith.constant 42 : i32` is standard MLIR syntax. Currently only generic `arith.constant() {value = 42 : i32} : i32` is accepted.

**Changes:**
- **`lib/Parser/Parser.cpp`** — `parseCustomOperation()`: add case for `arith.constant` that parses the integer literal and optional type
- **`lib/Dialect/Arith/ArithDialect.cpp`** — update `printOperation()` to print `arith.constant 42 : i32` form

**Files:** `lib/Parser/Parser.cpp`, `lib/Dialect/Arith/ArithDialect.cpp`
**Effort:** ~25 lines, low

---

### Phase 3 — Custom Parsers for `arith.subi`, `arith.divi`, `arith.cmpi`

These are used for nontrivial arithmetic (formula computation, loop bounds). Currently only generic format works.

**Changes:**
- **`lib/Parser/Parser.cpp`** — `parseCustomOperation()`: add cases for `arith.subi`, `arith.divi` (same operand style as `addi`/`muli`)
- **`lib/Parser/Parser.cpp`** — `parseCustomOperation()`: add case for `arith.cmpi` with predicate string (`"slt"`, `"eq"`, etc.)
- **`lib/Dialect/Arith/ArithDialect.cpp`** — update `printOperation()` accordingly

**Files:** `lib/Parser/Parser.cpp`, `lib/Dialect/Arith/ArithDialect.cpp`
**Effort:** ~30 lines, low

---

### Phase 4 — Structured Control Flow (SCF) Dialect

SCF provides high-level loop and if/else constructs. Needed for `scf.for` / `scf.yield`.

**Sub-phases:**

#### 4a — Dialect registration and operation classes

- **`include/mini_mlir/Dialect/SCF/SCFDialect.h`** — define `SCFDialect`, plus `ForOp`, `YieldOp` operation classes with builders
- **`lib/Dialect/SCF/SCFDialect.cpp`** — implement `parseOperation()`, `printOperation()`, `verifyOperation()`:
  - `scf.for %i = %lb to %ub step %step iter_args(%arg = %init) -> type { ... }` — region-based loop with induction variable and iteration-carried values
  - `scf.yield %val : type` — terminator for SCF regions
- **`lib/Dialect/SCF/CMakeLists.txt`** — CMake target `MiniMLIRSCFDialect`
- **`lib/Dialect/CMakeLists.txt`** — add `add_subdirectory(SCF)`

**Files:** 5 new files
**Effort:** ~350 lines, high

#### 4b — Region parsing improvements

`scf.for` contains a region with block arguments (induction variable, iter args). The region parser needs to handle:
- Block argument lists after `iter_args(...)`
- Proper nesting of regions within custom op parsers
- Forward block references in terminator ops (the `scf.yield` must target the enclosing `scf.for`)

**Changes:**
- **`lib/Parser/Parser.cpp`** — ensure `parseCustomOperation()` can parse ops containing regions inline (like `func.func` does); add support for parsing `(...) { ... }` region syntax in generic custom ops

**Files:** `lib/Parser/Parser.cpp`
**Effort:** ~80 lines, medium

#### 4c — Wire SCF into tool

- **`tools/mini-mlir-opt/main.cpp`** — register `SCFDialect`

**Files:** `tools/mini-mlir-opt/main.cpp`
**Effort:** ~5 lines

---

### Phase 5 — Vector Dialect (for `vector.print`)

`vector.print` is the standard MLIR way to output values. It's a simple op with no results and one operand.

**Sub-phases:**

#### 5a — Dialect registration

- **`include/mini_mlir/Dialect/Vector/VectorDialect.h`** — define `VectorDialect`, plus `PrintOp` operation class
- **`lib/Dialect/Vector/VectorDialect.cpp`** — implement `parseOperation()`, `printOperation()`, `verifyOperation()`:
  - `vector.print %val : type` — custom format with operand and optional type suffix
- **`lib/Dialect/Vector/CMakeLists.txt`** — CMake target `MiniMLIRVectorDialect`
- **`lib/Dialect/CMakeLists.txt`** — add `add_subdirectory(Vector)`

**Files:** 5 new files
**Effort:** ~150 lines, medium

#### 5b — Wire into tool

- **`tools/mini-mlir-opt/main.cpp`** — register `VectorDialect`
- **`tools/mini-mlir-opt/CMakeLists.txt`** — link `MiniMLIRVectorDialect`

**Files:** `tools/mini-mlir-opt/main.cpp`, `tools/mini-mlir-opt/CMakeLists.txt`
**Effort:** ~5 lines

---

### Phase 6 — CF Dialect: wire into tool

CF dialect (`cf.br`, `cf.cond_br`) exists at the source level but isn't registered in `mini-mlir-opt`. Needed for lowering SCF→CF and for direct use.

**Changes:**
- **`tools/mini-mlir-opt/main.cpp`** — register `CFDialect`
- **`tools/mini-mlir-opt/CMakeLists.txt`** — link `MiniMLIRCFDialect`

**Files:** `tools/mini-mlir-opt/main.cpp`, `tools/mini-mlir-opt/CMakeLists.txt`
**Effort:** ~5 lines, trivial

---

### Phase 7 — Pass Pipeline: SCF→CF Lowering

To actually run the code, SCF loops must be lowered to CF branches. This requires a real pass.

**Changes:**
- **`lib/Conversion/SCFToCF/SCFToCF.cpp`** — implement `scf.for` → `cf.br`/`cf.cond_br` conversion using the existing pass infrastructure
- **`include/mini_mlir/Conversion/SCFToCF.h`** — header
- **`lib/Conversion/CMakeLists.txt`** — add `add_subdirectory(SCFToCF)`
- Wire pass creation into tool or pass pipeline

**Files:** ~4 files
**Effort:** ~200 lines, high

---

### Phase 8 — Func→LLVM Lowering (for execution)

To execute the IR, `func.call` and `func.return` must be lowered to LLVM. (This is the eventual goal; for educational purposes, an interpreter-based runner would also work.)

**Changes:**
- Implement conversion patterns for `func.*` → LLVM dialect operations
- Set up `mini-mlir-runner` tool to JIT-compile and execute

**Files:** ~6 files
**Effort:** ~400 lines, very high

---

### Phase 9 — Integration Test: demo1.mlir round-trip

Once all dialects are implemented, verify the demo file parses, verifies, and prints identically.

**Changes:**
- **`test/Inputs/demo1.mlir`** — the demo file
- **`test/Demo/demo1.test`** — lit test: `RUN: mini-mlir-opt --verify %p/../Inputs/demo1.mlir | FileCheck %p/../Inputs/demo1.mlir`

**Files:** 2 new files
**Effort:** ~5 lines, trivial

---

## Summary

| Phase | Description | Files | Lines | Complexity |
|-------|-------------|-------|-------|------------|
| P1 | SymbolRefAttr parser + func.call fix | 2 | 15 | Low |
| P2 | `arith.constant` custom parser | 2 | 25 | Low |
| P3 | `arith.subi`/`divi`/`cmpi` custom parsers | 2 | 30 | Low |
| P4 | SCF dialect (`scf.for`/`scf.yield`) | 7 | 435 | High |
| P5 | Vector dialect (`vector.print`) | 5 | 150 | Medium |
| P6 | Wire CF dialect into tool | 2 | 5 | Trivial |
| P7 | SCF→CF lowering pass | 4 | 200 | High |
| P8 | Func→LLVM / runner tool | 6 | 400 | Very high |
| P9 | Integration test | 2 | 5 | Trivial |
| **Total** | | **~32** | **~1265** | |
