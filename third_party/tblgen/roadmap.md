# tblgen — LLVM TableGen Implementation Roadmap

## Overview

tblgen is a reimplementation of LLVM's TableGen — a domain-specific language (DSL) for generating repetitive, boilerplate-heavy C++ code from compact declarative descriptions. It is used extensively in LLVM's code generator to define instruction sets, register files, calling conventions, scheduling models, and more.

The system has three layers:

1. **Frontend**: Lexer → Parser → In-memory record database (`RecordKeeper`)
2. **Expression System**: Bang operators (`!add`, `!cast`, `!if`, etc.) and a rich type system (`bit`, `int`, `string`, `bits<n>`, `list<T>`, `dag`, record references)
3. **Backends**: Pluggable code generators that walk the record database and emit C++ code

---

## Phase 1 — Core Infrastructure (Foundation)

### 1.1 Type System (`lib/TableGen/Types.h` / `.cpp`)

- [ ] `RecTy` base class with `BitRecTy`, `BitsRecTy`, `IntRecTy`, `StringRecTy`, `ListRecTy`, `DagRecTy`, `RecordRecTy`
- [ ] Type uniquing via `RecordKeeper` (each type is a singleton per keeper)
- [ ] `typeIsConvertibleTo(to, from)` — implicit conversion rules (bit→int, int→bits<n>, etc.)
- [ ] `getClassOf()` / `isClassOf()` for `RecordRecTy`

### 1.2 Init (Expression) Hierarchy (`lib/TableGen/Init.h` / `.cpp`)

- [ ] `Init` base — `isComplete()`, `isConcrete()`, `getBit()`, `resolveReferences()`, `getAsString()`
- [ ] Leaf inits: `UnsetInit`, `BitInit`, `IntInit`, `StringInit`, `AnonymousNameInit`
- [ ] Composite inits: `BitsInit`, `ListInit`, `DagInit`, `DefInit`, `VarDefInit`
- [ ] Variable/field references: `VarInit`, `VarBitInit`, `FieldInit`, `VarListInit`
- [ ] Argument inits: `ArgumentInit` (positional and named)
- [ ] Resolution framework: `Resolver` base, `MapResolver`, `TrackableResolver`, `Init::resolveReferences()`
- [ ] Init uniquing via `RecordKeeper` (FoldingSet)

### 1.3 Lexer (`lib/TableGen/Lexer.h` / `.cpp`)

- [ ] Token types: identifiers, string/code literals, integer/hex/bin literals, keywords (`class`, `def`, `defm`, `defvar`, `foreach`, `if`, `let`, `assert`, etc.), bang operator tokens, punctuation
- [ ] `tgtok::TokKind` enum
- [ ] `TGLexer` class: `Lex()`, `LexInclude()`, `LexString()`, `LexCode()`, `LexIdentifier()`, `LexExclaim()`
- [ ] `#define`, `#ifdef`, `#ifndef` preprocessor support
- [ ] Nested `/* */` and `//` comment handling
- [ ] Source location tracking via `SMLoc`/`SMRange`

### 1.4 Parser (`lib/TableGen/Parser.h` / `.cpp`)

- [ ] `TGParser` class — recursive-descent parser
- [ ] Top-level: `ParseFile()` → `ParseObject()` loop
- [ ] `ParseClass()`, `ParseDef()`, `ParseDefm()`, `ParseDefSet()`, `ParseDefVar()`, `ParseDefType()`
- [ ] `ParseMultiClass()`, `ParseForeach()`, `ParseIf()`, `ParseLet()`, `ParseAssert()`
- [ ] `ParseTemplateArgList()`, `ParseRecordBody()`, `ParseParentClassList()`
- [ ] `ParseValue()`, `ParseSimpleValue()` — all value forms (integers, strings, lists, DAGs, bang ops, identifiers, paste `#`)
- [ ] `ParseOperation()` — all bang operators
- [ ] `ParseRangeList()`, `ParseSliceElements()`, `ParseDagArgList()`
- [ ] `ProcessForeachDefs()`, `ProcessIfDefs()`, `ResolveMulticlassDefs()`
- [ ] Type checking / inference in value contexts

### 1.5 Record System (`lib/TableGen/Record.h` / `.cpp`)

- [ ] `RecordVal` — typed field with name, value, kind (normal, template arg, non-concrete OK)
- [ ] `Record` — name, fields, template args, superclasses, record kind (def/anonymous/class/multiclass)
  - `getValue()`, `getValueInit()`, `setValue()`, `isSubClassOf()`
  - `resolveReferences()`, `resolveInitializerIfPossible()`
- [ ] `RecordKeeper` — top-level container
  - `getDef()`, `getClass()`, `getAllDerivedDefinitions(classRec)`
  - `addClass()`, `addDef()`, `addMultiClass()`
  - Init/type uniquing pools
- [ ] Record construction: `TGParser::InstantiateRecord()` / `AddSubClass()` / `AddSubMultiClass()`

### 1.6 Diagnostic Infrastructure (`lib/TableGen/Error.h` / `.cpp`)

- [ ] `PrintError()`, `PrintWarning()`, `PrintFatalNote()` with source locations
- [ ] `CheckAssert()` — runtime assertion evaluation during parsing
- [ ] `Dump()` statement support

### 1.7 Main Entry Point (`tools/tblgen/Main.cpp`)

- [ ] `TableGenMain()` — flag parsing, source file loading, parser invocation, backend dispatch
- [ ] `--gen-*` flag registration infrastructure (`TableGen::Emitter::Opt` / `OptClass`)
- [ ] Phase timing (`--time-phases`)
- [ ] `--dump-json` output (debug backend)

### Milestone: A `.td` file can be parsed and records printed with `--print-records`

---

## Phase 2 — Bang Operators & Expression Evaluation

### 2.1 Unary Operators (`UnOpInit`)
- [ ] `!cast<type>(x)`, `!tolower(x)`, `!toupper(x)`, `!not(x)`
- [ ] `!head(x)`, `!tail(x)`, `!size(x)`, `!empty(x)`
- [ ] `!getdagop(x)`, `!getdagopname(x)`
- [ ] `!logtwo(x)`, `!repr(x)`, `!listflatten(x)`, `!initialized(x)`

### 2.2 Binary Operators (`BinOpInit`)
- [ ] Arithmetic: `!add`, `!sub`, `!mul`, `!div` (with overflow/zero checks)
- [ ] Bitwise: `!and`, `!or`, `!xor`, `!shl`, `!sra`, `!srl`
- [ ] Comparison: `!eq`, `!ne`, `!lt`, `!le`, `!gt`, `!ge`
- [ ] List ops: `!listconcat`, `!listsplat`, `!listremove`, `!listelem`, `!listslice`
- [ ] String ops: `!strconcat`, `!interleave`
- [ ] DAG ops: `!con`, `!getdagarg`, `!getdagname`, `!setdagop`, `!setdagopname`
- [ ] Pattern: `!match`
- [ ] Range (binary form): `!range(start, end)`

### 2.3 Ternary Operators (`TernOpInit`)
- [ ] Conditional and construction: `!if(cond, then, else)`, `!dag(op, args, names)`
- [ ] Iteration: `!foreach(var, list, expr)`, `!filter(var, list, pred)`, `!sort(list, a, b, expr)`
- [ ] String: `!substr(s, start, len)`, `!find(s, sub)`
- [ ] Substitution: `!subst(target, replacement, expr)`
- [ ] DAG: `!setdagarg(dag, idx, val)`, `!setdagname(dag, idx, name)`
- [ ] Range (ternary form): `!range(start, end, step)`

### 2.4 Multi-way & Special Operators
- [ ] `!cond(c1: v1, c2: v2, ...)` — `CondOpInit`
- [ ] `!foldl(start, list, a, b, expr)` — `FoldOpInit`
- [ ] `!isa<type>(x)` — `IsAOpInit`
- [ ] `!exists<type>(x)` — `ExistsOpInit`
- [ ] `!instances<type>[regex]` — `InstancesOpInit`

### 2.5 Paste Operator (`#`)
- [ ] Name concatenation in `def`/`defm` (special mode: unrecognized IDs → literal strings)
- [ ] Value concatenation for strings and lists
- [ ] Trailing paste operator

### 2.6 Expression Folding (`Init::Fold()`)
- [ ] Constant folding when all operands are concrete
- [ ] Evaluation during `resolveReferences()`
- [ ] `!foldl` loop unrolling

### Milestone: All bang operators parse, type-check, fold, and produce correct values

---

## Phase 3 — Backend Framework & Basic Backends

### 3.1 Backend Registration (`lib/TableGen/TableGenBackend.h` / `.cpp`)

- [ ] `TableGen::Emitter::Opt` (function-based) and `OptClass` (class-based) registration
- [ ] `emitSourceFileHeader()` utility
- [ ] Backend skeleton pattern: constructor(RK) + `run(OS)`

### 3.2 Debug Backends
- [ ] `--print-records` — dump all records in text format
- [ ] `--detailed-records` — verbose record dump
- [ ] `--dump-json` — JSON serialization of all records

### 3.3 C++ Code Emission Utilities (`lib/TableGen/StringMatcher.h` / `.cpp`)
- [ ] `StringMatcher` — generate switch-based string → value lookup functions
- [ ] `StringToOffsetTable` — string → offset table generation

### 3.4 Common Backend Infrastructure (`utils/TableGen/Common/`)
- [ ] `CodeGenTarget` — target abstraction (target name, instruction namespace, etc.)
- [ ] `SubtargetFeatureInfo` — feature bit management
- [ ] `PredicateExpander` — predicate code generation
- [ ] Basic `CodeGenInstruction` and `CodeGenRegisters` plumbing
- [ ] GlobalISel shared utilities

### 3.5 Built-in Backends (start with simpler ones)

- [ ] **IntrinsicEmitter** — LLVM intrinsic function definitions (name, signature, attributes)
- [ ] **AttributeEmitter** — Clang/LLVM attribute definitions
- [ ] **SearchableTableEmitter** — generic searchable tables with primary keys
- [ ] **CallingConvEmitter** — calling convention determination tables
- [ ] **OptionParserEmitter** — `--help`/CLI option tables
- [ ] **DirectiveEmitter** — pragma/directive handling

### Milestone: `tblgen` can run `--gen-searchable-tables` and produce usable C++

---

## Phase 4 — Code-Generator Backends

### 4.1 Instruction Backends
- [ ] **CodeEmitterGen** — machine code encoder tables (encode MCInst → binary)
- [ ] **InstrInfoEmitter** — instruction info (opcodes, operands, properties)

### 4.2 Register Backends
- [ ] **RegisterInfoEmitter** — register file definitions, register classes, sub-registers
- [ ] **RegisterBankEmitter** — register bank definitions for GlobalISel

### 4.3 Assembly / Disassembly Backends
- [ ] **AsmWriterEmitter** — instruction → assembly string printer
- [ ] **AsmMatcherEmitter** — assembly string → MCInst parser (largest backend)
- [ ] **DecoderEmitter** — binary → MCInst disassembler tables

### 4.4 Instruction Selection Backends
- [ ] **DAGISelEmitter** — DAG-to-DAG instruction selection pattern matcher
  - `CodeGenDAGPatterns` — pattern representation (TreePattern, PatternToMatch)
  - `DAGISelMatcherGen` — pattern → matcher nodes
  - `DAGISelMatcherOpt` — matcher optimization
  - `DAGISelMatcherEmitter` — C++ code emission
- [ ] **FastISelEmitter** — FastISel table generation
- [ ] **GlobalISelEmitter** — GlobalISel pattern matcher
- [ ] **GlobalISelCombinerEmitter** — GlobalISel combiner rules

### 4.5 Scheduling & Subtarget Backends
- [ ] **SubtargetEmitter** — subtarget features, scheduling models (itineraries, machine model)
- [ ] **DFAPacketizerEmitter** — DFA-based VLIW packetizer

### 4.6 Other Backends
- [ ] **PseudoLoweringEmitter** — pseudo-instruction lowering
- [ ] **CompressInstEmitter** — compressed instruction tables
- [ ] **MacroFusionPredicatorEmitter** — macro fusion predicate generation
- [ ] **ExegesisEmitter** — LLVM Exegesis snippet generation
- [ ] **InstrDocsEmitter** — instruction documentation generation
- [ ] **CTagsEmitter** — CTags generation for `.td` files

### Milestone: `tblgen` can process an LLVM target `.td` hierarchy end-to-end

---

## Phase 5 — Advanced Features & Tooling

### 5.1 Performance & Optimization
- [ ] Lazy record resolution / on-demand field resolution
- [ ] Multithreaded multiclass expansion
- [ ] Bang operator constant folding at parse time
- [ ] Memory pooling for strings and inits

### 5.2 Correctness & Diagnostics
- [ ] Comprehensive error messages with source locations and hints
- [ ] Warning infrastructure (unused fields, type mismatches)
- [ ] Assertion evaluation (`--check-assertions`)
- [ ] Phase timing (`--time-phases`)

### 5.3 Language Features (Frontend)
- [ ] `defset` — definition set (ordered collection of defs)
- [ ] `deftype` — type alias definition
- [ ] `let append` / `let prepend` (accumulating let)
- [ ] Named template arguments (`Foo<name=val>`)
- [ ] Advanced `!foreach`/`!filter`/`!foldl` over records and DAGs

### 5.4 Developer Tooling
- [ ] TableGen Language Server (LSP) — completions, go-to-def, hover, diagnostics
- [ ] TableGen formatter (like `clang-format`)
- [ ] TableGen Jupyter kernel
- [ ] `.td` file dependency graph visualizer
- [ ] REPL / interactive evaluation

### 5.5 Backend SDK
- [ ] Stable C API for writing backends in languages other than C++
- [ ] Python bindings for rapid backend prototyping
- [ ] Backend testing framework (golden file tests)

### Milestone: Feature-complete, production-quality TableGen implementation

---

## Architecture Reference

```
.td file
    │
    ▼
┌─────────────────┐     ┌─────────────────┐
│   TGLexer       │────▶│   TGParser      │
│  (token stream) │     │ (recursive      │
└─────────────────┘     │  descent)       │
                        └────────┬────────┘
                                 │
                                 ▼
                    ┌──────────────────────┐
                    │    RecordKeeper      │
                    │  ┌────────────────┐  │
                    │  │ Record* (defs) │  │
                    │  │ Record* (class)│  │
                    │  │ MultiClass*    │  │
                    │  │  Init* uniques │  │
                    │  │  RecTy* uniques│  │
                    │  └────────────────┘  │
                    └──────────┬───────────┘
                               │
                               ▼
                    ┌──────────────────────┐
                    │  Backend Framework   │
                    │  TableGen::Emitter   │
                    │  (--gen-* dispatch)  │
                    └──────────┬───────────┘
                               │
                 ┌─────────────┼─────────────┐
                 ▼             ▼             ▼
          CodeEmitterGen  RegisterInfo   AsmWriter  ...
                 │             │             │
                 ▼             ▼             ▼
            .inc C++      .inc C++      .inc C++
```

### Key Data Flow

1. **Lexing**: `.td` file → stream of tokens (`tgtok::TokKind`)
2. **Parsing**: tokens → `Record` objects in `RecordKeeper`, with `Init` expression trees for field values
3. **Resolution**: `Init::resolveReferences()` resolves variable references, calls `Fold()` for constant evaluation
4. **Backend**: callback receives `const RecordKeeper&`, walks `getAllDerivedDefinitions()`, reads field values, emits C++

### Key Types

| Type     | Description                     |
|----------|----------------------------------|
| `bit`    | Boolean (0 or 1)                |
| `int`    | 64-bit signed integer           |
| `string` | Character string                |
| `code`   | Alias for `string`              |
| `bits<n>`| Fixed-width bit vector          |
| `list<T>`| Homogeneous list of type T      |
| `dag`    | Directed Acyclic Graph node     |
| ClassID  | Reference to a class by name    |

### Init Hierarchy (Expression Nodes)

```
Init
 ├── UnsetInit (?)                    ── TypedInit
 ├── ArgumentInit                     │   ├── BitInit (true/false)
 ├── DefInit (record ref)             │   ├── IntInit
 ├── VarDefInit (class<args> ref)     │   ├── StringInit
 ├── AnonymousNameInit                │   ├── BitsInit ({a,b,c})
 └── TypedInit                        │   ├── ListInit ([a,b,c])
      ├── VarInit (variable ref)      │   ├── DagInit ((op a,b))
      ├── VarBitInit (var{N})         │   ├── FieldInit (rec.field)
      ├── VarListInit (var[i])        │   └── OpInit (bang operators)
      │                                    ├── UnOpInit  (!cast, !head, etc.)
      │                                    ├── BinOpInit (!add, !eq, etc.)
      │                                    ├── TernOpInit (!if, !dag, etc.)
      │                                    ├── CondOpInit (!cond)
      │                                    └── FoldOpInit (!foldl)
      └── ... (other typed inits)
```
