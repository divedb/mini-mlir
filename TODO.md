✓Explore Task — Explore mini-mlir codebase
↳ 122 toolcalls · 3m 25s
ctrl+x down view subagents
+ Thought: 517ms
✓Explore Task — Research MLIR features/capabilities
↳ 11 toolcalls · 57.5s
ctrl+x down view subagents
+ Thought: 735ms
Here's a comprehensive comparison of what mini-mlir is missing vs real MLIR:
Dialects
mini-mlir has 5 dialects (builtin, arith, cf, func, toy). MLIR has 45+. Missing notably:
- scf (structured control flow – loops, if/else)
- tensor/memref (core tensor and buffer ops)
- vector (vector-level operations)
- math/complex (math intrinsics)
- linalg (high-level linear algebra)
- affine (polyhedral loops)
- llvm/nvvm/rocdl/spirv (codegen targets)
- gpu (GPU abstractions)
- bufferization (memory management passes)
- transform (IR transformation with PDLL)
Passes & Transformations
None implemented. The pass infrastructure is complete, but all run() bodies are stubs. MLIR has ~1000 passes: canonicalize, CSE, inlining, SCCP, symbol DCE, bufferization, all dialect conversions, GPU kernel outlining, etc.
Conversions
One stub exists (ToyToArith) with empty pattern list. MLIR has full lowering pipelines: Arith→LLVM, SCF→CF, Func→LLVM, MemRef→LLVM, Linalg→Loops, GPU→NVVM/ROCDL, TOSA→Arith, etc.
Codegen / JIT
None. MLIR has a full LLVM IR translation pipeline (translateModuleToLLVMIR) and ExecutionEngine wrapping ORC JIT, plus mlir-runner for executing IR.
TableGen Backends
mini-mlir has 2 backends: --print-records and --gen-mlir-op-decls/defs. MLIR's mlir-tblgen has ~15: op/pass/enum/dialect doc gen, DRR rewrite gen, LLVM intrinsic gen, directive gen, interface gen, etc.
Type System
mini-mlir has 10 types. MLIR has all of these plus many more: complex types, LLVM pointer/struct/array types, SPIR-V types, etc.
Tools
mini-mlir has one stub tool (mini-mlir-opt). MLIR ships: mlir-opt, mlir-translate, mlir-runner, mlir-reduce, mlir-rewrite, mlir-query, mlir-lsp-server, mlir-pdll, mlir-parser-fuzzer, etc.
Other missing pieces
- No C API (MLIR has mlir-c/ for Python/Rust/Go bindings)
- No async dialect (coroutine-based async execution)
- No GPU support (NVVM/ROCDL/SPIR-V backends)
- No symbol table infrastructure (name resolution)
- No source locations on operations (TODOs in verifier)
- No lit integration tests (test dir is empty)
- No documentation (docs dir is empty)
- No build-time TableGen integration (ODS .td files not wired into CMake)
- Successor tracking in CF dialect is incomplete (block refs are placeholder attributes)
- No func dialect auto-generation (hand-written copies of builtin func/return)