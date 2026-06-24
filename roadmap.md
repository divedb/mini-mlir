# Mini-MLIR Roadmap

## Goal
Lower `demo1.mlir` (and eventually arbitrary programs) all the way to LLVM IR:
```
demo1.mlir → mini-mlir-opt → mini-mlir-translate → LLVM IR → executable
```

The pipeline must handle:

```mlir
func.func @main() -> i32 {
  %c42 = arith.constant 42 : i32
  return %c42 : i32
}
```

## Current State

| Dialect | Ops | Parser | Printer | Verifier |
|---------|-----|--------|---------|----------|
| Arith | 7 | **Missing** | Full | Full |
| Func | 5 | Full | Full | Partial |
| SCF | 2 | Full | Full | Minimal |
| CF | 4 | Placeholder | **Incomplete** | Minimal |
| Toy | 9 | Near-full | Full | Full |
| Vector | 1 | Full | Full | Minimal |
| Builtin | 3 | **Missing** | Full | Minimal |

**Conversions:** SCF→CF works. Toy→Arith is a stub (zero patterns). **No MemRef or LLVM dialect exists.**

---

## Phase 1 — Serialization Foundation

Make every dialect round-trip-capable so conversion outputs can be re-parsed.

- [ ] **Arith parser** — `parseOperation` for all 7 ops (`addi`, `subi`, `muli`, `divi`, `addf`, `constant`, `cmpi`). These already have printers and verifiers.
- [ ] **Builtin parser** — `parseOperation` for `builtin.module`, `builtin.func`, `builtin.return`.
- [ ] **CF printer/parser** — Proper block destinations and operand lists in `cf.br`/`cf.cond_br`/`cf.switch`. Fix `SwitchOp::getDefaultDest` returning nullptr.
- [ ] **Add round-trip tests** — Parse + print + re-parse + verify all dialect ops.

---

## Phase 2 — Toy → Arith Pipeline

Complete the Toy → Arith conversion to enable running toy programs through the lowering stack.

- [ ] **Implement `populateToyToArithConversionPatterns`** — Lower `toy.constant`, `toy.add`, `toy.mul`, `toy.transpose`, `toy.reshape` to `arith.*` ops.
- [ ] **Implement `populateToyToFuncConversionPatterns`** — Lower `toy.func`/`toy.return`/`toy.generic_call` to `func.*` ops.
- [ ] **Wire `--toy-to-arith` flag** into `mini-mlir-opt` (or a general pass pipeline mechanism).
- [ ] **Test end-to-end**: `toy` program → `arith` + `func` → verify.

---

## Phase 3 — Pass Pipeline Infrastructure

Replace the single `--convert-scf-to-cf` flag with a proper pass pipeline so multiple conversions can run sequentially.

- [ ] **Pass pipeline CLI** — Accept `--pass-pipeline='builtin.module(func-convert-scf-to-cf,func-to-llvm)'` or similar.
- [ ] **Pass registration** — Each conversion self-registers; `mini-mlir-opt` discovers them.
- [ ] **IR printing between passes** — `--print-ir-before/after` for debugging.

---

## Phase 4 — MemRef Dialect

Memory operations are required for LLVM lowering (allocas, loads, stores, GEPs). Real MLIR lowers tensors → memrefs before → LLVM.

- [ ] **MemRef dialect definition** — Ops: `memref.alloca`, `memref.alloca_scope`, `memref.load`, `memref.store`, `memref.get_global`, `memref.global`. Types extend the existing `MemRefType` class.
- [ ] **MemRef type conversion** — `TypeConverter` support converting tensor types to memref types.
- [ ] **`--convert-arith-to-memref`** or integrate with func lowering.
- [ ] **Tests** — Parse, verify, print MemRef ops.

---

## Phase 5 — LLVM Dialect

- [ ] **LLVM dialect definition** — Ops wrapping core LLVM IR: `llvm.mlir.constant`, `llvm.alloca`, `llvm.load`, `llvm.store`, `llvm.getelementptr`, `llvm.call`, `llvm.return`, `llvm.br`, `llvm.cond_br`, `llvm.icmp`, `llvm.add`, `llvm.sub`, `llvm.mul`, `llvm.sdiv`, etc.
- [ ] **LLVM type mapping** — `LLVMType` wrapping the full LLVM type system (`i1`, `i32`, `ptr`, `struct`, `array`, `function`).
- [ ] **LLVM dialect parser/printer/verifier** — Full round-trip support.

---

## Phase 6 — Func → LLVM Conversion

The core lowering pass. This is the hardest phase.

- [ ] **Func → LLVM type converter**:
  - `IntegerType` → `!llvm.iN`
  - `FloatType` → `!llvm.fN`
  - `IndexType` → `!llvm.i64` (or pointer-width)
  - `FunctionType` → `!llvm.fun` (with proper calling convention)
  - `MemRefType` → `!llvm.ptr<struct<...>>` (or a bare pointer in the simple case)
- [ ] **Func → LLVM op patterns**:
  - `func.func` → `llvm.func` with converted types
  - `func.call` → `llvm.call`
  - `func.return` → `llvm.return`
  - `arith.addi` → `llvm.add`
  - `arith.constant` → `llvm.mlir.constant`
  - `cf.br` → `llvm.br`
  - `cf.cond_br` → `llvm.cond_br`
  - All other arith ops → corresponding LLVM ops
- [ ] **MemRef lowering patterns**:
  - `memref.alloca` → `llvm.alloca`
  - `memref.load` → `llvm.load`
  - `memref.store` → `llvm.store`
- [ ] **Integration test**: Lower `demo1.mlir` to LLVM dialect.

---

## Phase 7 — LLVM IR Emission (`mini-mlir-translate`)

- [ ] **Build `mini-mlir-translate`** tool (analogous to `mlir-translate`).
- [ ] **LLVM dialect → LLVM IR text** — Walk LLVM dialect ops and emit LLVM assembly via the LLVM C API or manual string emission.
- [ ] **Round-trip test**: LLVM dialect → LLVM IR → assemble → verify.

---

## Phase 8 — End-to-End Execution

- [ ] **Integration test**: `demo1.mlir` → `mini-mlir-opt --pass-pipeline='...'` → `mini-mlir-translate --emit-llvm` → `llc` → executable.
- [ ] **JIT runner** (optional): Use LLVM ORC JIT to execute `.mlir` directly.
- [ ] **Benchmark** against hand-written LLVM IR for performance parity.

---

## Phase 9 — Advanced Features

- [ ] **Canonicalization patterns** — `arith.addi(x, 0) → x`, constant folding, dead code elimination, common subexpression elimination.
- [ ] **Op folding** — Hook up `OpFolder` with pattern infrastructure.
- [ ] **CSE pass** — Complete the existing stub.
- [ ] **Verifier completeness** — Fill all stub verifiers.
- [ ] **Toy → Arith + SCF** — Lower `toy.reshape` and `toy.transpose` to SCF loops.
- [ ] **SCF parallel loops** — `scf.parallel`, `scf.reduce`, `scf.forall`.
- [ ] **Vector lowering** — Lower `vector.print` + unary/binary vector ops.
- [ ] **MLIR tablegen backend** — `--gen-op-decls`/`--gen-op-defs` from `.td` files to automate op boilerplate generation.
- [ ] **Dialect conversion framework** — Complete the existing `DialectConversion.cpp` with proper type conversion, pattern application, and legalization.

---

## Quick Wins (Pre-Phase 1)

Small tasks that can be done independently:

- [ ] `SwitchOp::getDefaultDest()` and `getCaseDest()` return correct blocks
- [ ] `cf.br` printer prints real destination block names instead of hardcoded `^dest`
- [ ] `cf.cond_br` printer prints true/false successor operand lists
- [ ] Add `create()` methods to `BuiltinOps` (`ModuleOp::create`, `FuncOp::create`)
- [ ] `CmpIOp` parser from text
