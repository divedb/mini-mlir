# Mini-MLIR Parser Alignment Roadmap

This roadmap tracks the work to make `lib/Parser/Parser.cpp` closer to the
upstream MLIR assembly parser architecture while keeping the mini-MLIR codebase
small and incremental.

## Completed Parser Alignment Work

- [x] Split module parsing into a top-level parser loop.
  - `parseModule()` now delegates to `parseTopLevel(...)`.
  - Legacy `module { ... }` syntax is still accepted.
  - Top-level stray `}` is now an error.
  - Tokens after a legacy module wrapper are rejected.

- [x] Add top-level declaration handling.
  - Top-level attribute aliases: `#alias = ...`.
  - Top-level type aliases: `!alias = ...`.
  - Alias lookup in `parseAttribute()` and `parseType()`.

- [x] Add a finalization hook.
  - `finalizeTopLevel()` exists as the top-level parser completion hook.
  - `finalizeRegion()` exists for region-local validation.

- [x] Parse `builtin.module` as a real operation.
  - Accepts `builtin.module { ... }`.
  - Prints `builtin.module { ... }` instead of generic `builtin.module()`.

- [x] Share braced-region parsing.
  - Added `parseBracedRegion(...)`.
  - Used by `builtin.module`, `func.func`, and `llvm.func`.

- [x] Separate custom parser failure from generic fallback.
  - Custom parser branches now mark when they handled an op name.
  - A handled parser returning `nullptr` is treated as parse failure.

- [x] Add region-local block label validation.
  - Forward block references are allowed.
  - Undefined block labels fail during region finalization.
  - Duplicate block labels fail within a region.
  - Labels may be reused in separate regions/functions.

- [x] Add region-local SSA scoping.
  - Function args and block args are scoped to their region.
  - External function declaration args do not leak into top-level parsing.
  - `scf.for` induction/iter args are scoped to the loop body.

- [x] Add duplicate SSA result detection.
  - Duplicate SSA result names fail in the same region scope.
  - The same SSA name may be reused in separate functions/regions.

- [x] Make parser errors fatal for the current parse.
  - `emitError()` sets parser error state.
  - Partially parsed operations are destroyed when an error is detected.

## Next Implementation Steps

### 1. Validate Branch Successor Operands

Add CFG operand checks in `finalizeRegion()`.

- [x] For `cf.br`, verify operand count equals destination block argument count.
- [x] For `cf.br`, verify operand types match destination block argument types.
- [x] For `cf.cond_br`, split operands using `num_true_operands`.
- [x] For `cf.cond_br`, validate true and false successor operands separately.
- [x] For `cf.switch`, validate default and case successor operand groups.
- [x] Emit diagnostics that name the operation and destination block.

Examples that should fail:

```mlir
cf.br ^bb1()
^bb1(%x: i32):
```

```mlir
cf.br ^bb1(%a, %a)
^bb1(%x: i32):
```

```mlir
cf.br ^bb1(%a_i32)
^bb1(%x: f32):
```

### 2. Improve SSA Parsing And Diagnostics

- [x] Track source locations for SSA definitions and uses.
- [x] Report duplicate SSA definitions at the defining token location.
- [x] Report undeclared SSA uses at the use token location.
- [ ] Consider placeholder values for forward SSA references if the IR supports
      safe replacement later.
- [ ] If placeholders are added, resolve them during `finalizeRegion()`.

### 3. Strengthen Region State Management

- [x] Introduce an explicit parser scope object for regions.
- [x] Use RAII-style restoration for:
  - current region
  - block table
  - defined block set
  - SSA value table
- [x] Avoid manual restore lambdas in future region parsers.
- [x] Make `parseRegion()` use the same scoped state as `parseBracedRegion()`.

### 4. Split Custom Operation Parsing By Dialect

`parseCustomOperation()` is too large. Split it into dialect-oriented helpers.

- [x] `parseBuiltinOperation(...)`
- [x] `parseFuncOperation(...)`
- [x] `parseArithOperation(...)`
- [x] `parseSCFOperation(...)`
- [x] `parseCFOperation(...)`
- [x] `parseVectorOperation(...)`
- [x] `parseLLVMOperation(...)`

Target shape:

```cpp
Operation* Parser::parseCustomOperation(StringRef opName) {
  if (auto* op = parseBuiltinOperation(opName)) return op;
  if (customOperationParserHandled_) return nullptr;
  if (auto* op = parseFuncOperation(opName)) return op;
  ...
  return nullptr;
}
```

Longer term, replace the handled flag with an explicit result type:

```cpp
enum class CustomParseStatus {
  NotHandled,
  Parsed,
  Failed,
};
```

or:

```cpp
FailureOr<Operation*> parseCustomOperation(StringRef opName);
```

### 5. Improve Generic Operation Parsing

Move closer to MLIR's generic operation parser.

- [x] Support quoted generic operation names: `"dialect.op"`.
- [x] Support generic result type syntax closer to MLIR.
- [x] Support generic regions instead of requiring custom parsers.
- [x] Support successors in generic operation syntax.
- [x] Support operation locations: `loc(...)`.
- [x] Support attributes with clearer separation; operation properties are
      intentionally unsupported until the IR grows property storage.

Potential intermediate mini syntax:

```mlir
some.op {
  ...
}
```

Longer-term MLIR-like generic syntax:

```mlir
"some.op"(%arg0) ({
  ...
}) : (i32) -> ()
```

### 6. Add File Metadata And Resource Sections

Upstream MLIR top-level parsing handles file metadata.

- [x] Decide whether mini-MLIR should support `{-# ... #-}`.
- [x] If yes, add lexer support for file metadata delimiters.
- [x] Parse dialect resource metadata.
      Mini-MLIR currently recognizes and skips resource sections because the IR
      has no resource manager.
- [x] Parse external resource metadata.
      Mini-MLIR currently recognizes and skips resource sections because the IR
      has no resource manager.
- [x] Unknown metadata should produce clear diagnostics or warnings.
      Unterminated metadata blocks now produce lexer diagnostics and fail parse.

### 7. Improve Alias Support

- [ ] Track alias source locations.
- [ ] Preserve aliases in printer output when possible.
- [ ] Add tests for duplicate aliases.
- [ ] Add tests for aliases with `.` being rejected.
- [ ] Decide whether aliases should be module-global or parser-global.

### 8. Add Parser Tests

The current build tree does not register CTest tests, but parser coverage should
be added or wired up.

- [ ] Test `builtin.module { ... }`.
- [ ] Test legacy `module { ... }`.
- [ ] Test tokens after legacy `module { ... }` fail.
- [ ] Test stray top-level `}` fails.
- [ ] Test top-level type aliases.
- [ ] Test top-level attribute aliases.
- [ ] Test duplicate aliases fail.
- [ ] Test undefined block references fail.
- [ ] Test duplicate block labels fail.
- [ ] Test duplicate SSA result names fail.
- [ ] Test SSA names do not leak across functions.
- [ ] Test function arguments do not leak to top level.
- [ ] Test `scf.for` induction variable does not leak after the loop.
- [ ] Test malformed known custom ops do not fall back to generic parsing.

### 9. Clean Up Existing Warnings

These warnings are not introduced by the roadmap itself, but they obscure parser
work.

- [x] Fix `StringRef` constexpr comparison warnings.
- [x] Handle ignored `[[nodiscard]]` parse results.
- [x] Review `ArrayRef` initializer-list lifetime warnings.

### 10. Longer-Term Architecture

Move toward the upstream separation of concerns.

- [ ] Keep `Parser` for shared lexer/type/attribute helpers.
- [ ] Add a `TopLevelOperationParser`-like layer.
- [ ] Add an `OperationParser`-like layer for operation, SSA, block, and region
      state.
- [ ] Move finalization logic into operation/region parser state.
- [ ] Keep public parse utilities small:
  - `parseModule(...)`
  - `parseOperation(...)`
  - `parseType(...)`
  - `parseAttribute(...)`

## Verification Commands

Build:

```sh
cmake --build build_wsl
```

Run parser smoke tests through the CLI:

```sh
env LSAN_OPTIONS=detect_leaks=0 build_wsl/bin/mini-mlir-opt < input.mlir
```

`LSAN_OPTIONS=detect_leaks=0` is currently needed in this environment because
LeakSanitizer does not work reliably under the runner.
