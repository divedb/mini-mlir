#include "MLIRDialectGen.h"
#include "tblgen/TableGen/TableGenBackend.h"

#include <algorithm>
#include <cassert>
#include <map>
#include <set>

namespace tblgen {

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static std::string getGuardName(const std::string &dialectName) {
  std::string g = "MINI_MLIR_DIALECT_";
  for (char c : dialectName) g += toupper(c);
  g += "_DIALECT_H";
  return g;
}

// Map TableGen type record name → C++ type construction expression.
static std::string getTypeBuilder(const std::string &typeName,
                                  const std::string &ctxVar) {
  if (typeName == "I1")     return "IntegerType::get(" + ctxVar + ", 1)";
  if (typeName == "I8")     return "IntegerType::get(" + ctxVar + ", 8)";
  if (typeName == "I16")    return "IntegerType::get(" + ctxVar + ", 16)";
  if (typeName == "I32")    return "IntegerType::get(" + ctxVar + ", 32)";
  if (typeName == "I64")    return "IntegerType::get(" + ctxVar + ", 64)";
  if (typeName == "F16")    return "FloatType::getF16(" + ctxVar + ")";
  if (typeName == "F32")    return "FloatType::getF32(" + ctxVar + ")";
  if (typeName == "F64")    return "FloatType::getF64(" + ctxVar + ")";
  if (typeName == "Index")  return "IndexType::get(" + ctxVar + ")";
  // Fallback – emit the raw name; user can override.
  return typeName;
}

// ---------------------------------------------------------------------------
// Parsed representation of an operand / result from a DAG
// ---------------------------------------------------------------------------

struct DagElement {
  std::string name;
  std::string typeName;   // TableGen record name (e.g. "I32")
  bool       isVariadic = false;
};

struct OpDescriptor {
  std::string dialectName;     // "arith"
  std::string cppClassName;    // "AddIOp"
  std::string mnemonic;        // "addi"
  std::string summary;
  std::string description;
  std::vector<DagElement> operands;
  std::vector<DagElement> results;
  std::vector<std::string> traits;
  std::string extraDecl;
};

// ---------------------------------------------------------------------------
// Parse a dag such as (ins I32:$lhs, I32:$rhs) into a list of DagElement.
// ---------------------------------------------------------------------------

static std::vector<DagElement> parseDagArgs(const DagInit *dag) {
  std::vector<DagElement> out;
  if (!dag) return out;
  for (unsigned i = 0; i < dag->getNumArgs(); ++i) {
    DagElement el;
    el.name = dag->getArgName(i);
    auto *arg = dag->getArg(i);
    if (auto *def = dynamic_cast<const DefInit *>(arg))
      el.typeName = def->getDef()->getName();
    else
      el.typeName = arg->getAsString();
    out.push_back(std::move(el));
  }
  return out;
}

// ---------------------------------------------------------------------------
// Collect all Op records and build descriptors.
// ---------------------------------------------------------------------------

static std::vector<OpDescriptor> collectOps(const RecordKeeper &RK) {
  std::vector<OpDescriptor> ops;

  // Find all records derived from class "Op"
  auto *opClass = RK.getClass("Op");
  if (!opClass) return ops;

  for (auto &[name, rec] : RK.Records) {
    if (rec->isAnonymous()) continue;
    if (!rec->isSubClassOf(opClass)) continue;

    OpDescriptor op;

    // Name of the record → C++ class name
    op.cppClassName = rec->getName();

    // Dialect name – look up the `dialect` field (a DefInit).
    if (auto *dialectVal = rec->getValue("dialect")) {
      if (auto *di = dynamic_cast<const DefInit *>(dialectVal->Value)) {
        auto *dialectDef = di->getDef();
        op.dialectName = dialectDef->getValueAsString("name");
      }
    }

    op.mnemonic   = rec->getValueAsString("op_mnemonic");
    op.summary    = rec->getValueAsString("summary");
    op.description = rec->getValueAsString("description");

    // Traits
    op.traits = rec->getValueAsListOfStrings("traits");

    // Extra class declaration
    op.extraDecl = rec->getValueAsString("extraClassDeclaration");

    // Parse arguments (ins dag)
    if (auto *argsVal = rec->getValue("arguments")) {
      if (auto *dag = dynamic_cast<const DagInit *>(argsVal->Value))
        op.operands = parseDagArgs(dag);
    }

    // Parse results (outs dag)
    if (auto *resVal = rec->getValue("results")) {
      if (auto *dag = dynamic_cast<const DagInit *>(resVal->Value))
        op.results = parseDagArgs(dag);
    }

    ops.push_back(std::move(op));
  }

  // Stable sort by dialect then class name
  std::sort(ops.begin(), ops.end(),
            [](const OpDescriptor &a, const OpDescriptor &b) {
              if (a.dialectName != b.dialectName)
                return a.dialectName < b.dialectName;
              return a.cppClassName < b.cppClassName;
            });
  return ops;
}

// ---------------------------------------------------------------------------
// Collect all Dialect records.
// ---------------------------------------------------------------------------

static std::vector<Record *> collectDialects(const RecordKeeper &RK) {
  auto *dialectClass = RK.getClass("Dialect");
  if (!dialectClass) return {};

  std::vector<Record *> dialects;
  for (auto &[name, rec] : RK.Records) {
    if (rec->isAnonymous()) continue;
    if (rec->isSubClassOf(dialectClass))
      dialects.push_back(rec.get());
  }
  return dialects;
}

// ---------------------------------------------------------------------------
// Emit the C++ name of the result-type argument for the create() method.
// When there is exactly one result and it is of a known Type subclass we
// emit a handy default.  Otherwise emit the type-name literal.
// ---------------------------------------------------------------------------

static std::string resultTypeArg(const OpDescriptor &op,
                                 const std::string &ctxVar) {
  if (op.results.size() == 1) {
    if (op.operands.size() == 1)
      return op.operands[0].name + ".getType()";
    if (op.operands.size() > 1) {
      // All operands same type? use first.
      return op.operands[0].name + ".getType()";
    }
    // No operands – use type builder
    return getTypeBuilder(op.results[0].typeName, ctxVar);
  }
  // Multiple results – emit type constructor for each.
  std::string s = "{";
  for (size_t i = 0; i < op.results.size(); ++i) {
    if (i) s += ", ";
    // Prefer operand-derived type if we can guess.
    s += getTypeBuilder(op.results[i].typeName, ctxVar);
  }
  s += "}";
  return s;
}

// ---------------------------------------------------------------------------
// Emit a single op class declaration.
// ---------------------------------------------------------------------------

static void emitOpClass(const OpDescriptor &op, std::string &OS) {
  OS += "/// " + op.summary + "\n";
  if (!op.description.empty())
    OS += "///\n/// " + op.description + "\n";
  OS += "class " + op.cppClassName + " {\n";
  OS += "public:\n";
  OS += "  explicit " + op.cppClassName + "(Operation *op) : operation_(op) {}\n\n";

  // getOperation()
  OS += "  /// Get the underlying operation.\n";
  OS += "  [[nodiscard]] Operation *getOperation() const { return operation_; }\n\n";

  // Operand accessors (named)
  for (size_t i = 0; i < op.operands.size(); ++i) {
    std::string capName = op.operands[i].name;
    capName[0] = toupper(capName[0]);
    OS += "  /// Get the " + op.operands[i].name + " operand.\n";
    OS += "  [[nodiscard]] Value get" + capName + "() const {\n";
    OS += "    return operation_->getOperand(" + std::to_string(i) + ");\n";
    OS += "  }\n\n";
  }

  // Result accessors (named)
  for (size_t i = 0; i < op.results.size(); ++i) {
    std::string capName = op.results[i].name;
    capName[0] = toupper(capName[0]);
    OS += "  /// Get the " + op.results[i].name + " result.\n";
    OS += "  [[nodiscard]] Value get" + capName + "() const {\n";
    OS += "    return operation_->getResult(" + std::to_string(i) + ");\n";
    OS += "  }\n\n";
  }

  // getOperationName()
  OS += "  static constexpr StringRef getOperationName() {\n";
  OS += "    return \"" + op.dialectName + "." + op.mnemonic + "\";\n";
  OS += "  }\n\n";

  // create() signature
  OS += "  static Operation *create(MLIRContext *ctx";
  for (auto &operand : op.operands) {
    OS += ", Value " + operand.name;
  }
  // If there are results but no operands, add explicit Type parameter.
  if (op.operands.empty() && !op.results.empty()) {
    OS += ", Type type";
  }
  OS += ");\n";

  // Extra declarations
  if (!op.extraDecl.empty()) {
    OS += "\n" + op.extraDecl + "\n";
  }

  OS += "\nprivate:\n";
  OS += "  Operation *operation_;\n";
  OS += "};\n\n";
}

// ---------------------------------------------------------------------------
// Emit a single op class create() definition.
// ---------------------------------------------------------------------------

static void emitOpCreate(const OpDescriptor &op, std::string &OS) {
  // Build result-types vector
  std::string resultTypes;
  if (op.results.size() == 1) {
    // Use the heuristic result-type expression.
    resultTypes = resultTypeArg(op, "ctx");
  } else if (op.results.empty()) {
    resultTypes = "{}";
  } else {
    // Multiple explicit types.
    resultTypes = "{";
    for (size_t i = 0; i < op.results.size(); ++i) {
      if (i) resultTypes += ", ";
      resultTypes += getTypeBuilder(op.results[i].typeName, "ctx");
    }
    resultTypes += "}";
  }

  // Build operands vector
  std::string operandsList;
  for (size_t i = 0; i < op.operands.size(); ++i) {
    if (i) operandsList += ", ";
    operandsList += op.operands[i].name;
  }

  // Build attributes vector (none for now – we use NamedAttribute{} for
  // unhandled attributes).
  std::string attrsList = "{}";

  OS += "Operation *" + op.cppClassName + "::create(MLIRContext *ctx";
  for (auto &operand : op.operands) {
    OS += ", Value " + operand.name;
  }
  if (op.operands.empty() && !op.results.empty()) {
    OS += ", Type type";
    // Recompute resultTypes for the no-operand-with-result case.
    if (op.results.size() == 1) {
      resultTypes = "type";
    }
  }
  OS += ") {\n";
  OS += "  return Operation::create(ctx, getOperationName(),";
  OS += " {" + operandsList + "},";
  OS += " " + resultTypes + ",";
  OS += " " + attrsList + ");\n";
  OS += "}\n\n";
}

// ---------------------------------------------------------------------------
// Emit the full header for a set of ops (grouped by dialect).
// ---------------------------------------------------------------------------

static void emitDecls(const std::vector<OpDescriptor> &ops,
                      std::string &OS) {
  if (ops.empty()) return;

  // Determine dialects involved.
  std::set<std::string> dialects;
  for (auto &op : ops) dialects.insert(op.dialectName);

  // Use first dialect for the include guard.
  std::string guard = getGuardName(*dialects.begin());

  OS += "//===- TableGen'erated MLIR op declarations";
  OS += " ------------------------------*- C++ -*-===//\n";
  OS += "//\n";
  OS += "// Do NOT edit this file – it is generated by tblgen.\n";
  OS += "//\n";
  OS += "//===----------------------------------------------------------------------===//\n\n";

  OS += "#ifndef " + guard + "\n";
  OS += "#define " + guard + "\n\n";

  OS += "#include \"mini_mlir/IR/Dialect.h\"\n";
  OS += "#include \"mini_mlir/IR/Operation.h\"\n";
  OS += "#include \"mini_mlir/IR/Types.h\"\n";
  OS += "#include \"mini_mlir/IR/Value.h\"\n";
  OS += "#include \"mini_mlir/IR/Attributes.h\"\n\n";

  OS += "namespace mini_mlir {\n\n";

  for (auto &dialect : dialects) {
    OS += "//===----------------------------------------------------------------------===//\n";
    OS += "// " + dialect + " dialect operations\n";
    OS += "//===----------------------------------------------------------------------===//\n\n";
    OS += "namespace " + dialect + " {\n\n";

    for (auto &op : ops) {
      if (op.dialectName != dialect) continue;
      emitOpClass(op, OS);
    }

    OS += "} // namespace " + dialect + "\n\n";
  }

  OS += "} // namespace mini_mlir\n\n";
  OS += "#endif // " + guard + "\n";
}

// ---------------------------------------------------------------------------
// Emit the source definitions for the create() methods.
// ---------------------------------------------------------------------------

static void emitDefs(const std::vector<OpDescriptor> &ops,
                     std::string &OS) {
  if (ops.empty()) return;

  OS += "//===- TableGen'erated MLIR op definitions";
  OS += " -------------------------------*- C++ -*-===//\n";
  OS += "//\n";
  OS += "// Do NOT edit this file – it is generated by tblgen.\n";
  OS += "//\n";
  OS += "//===----------------------------------------------------------------------===//\n\n";

  OS += "#include \"mini_mlir/IR/Context.h\"\n";
  OS += "#include \"mini_mlir/IR/Types.h\"\n\n";

  // Group by dialect so we can wrap in the correct namespace.
  std::set<std::string> dialects;
  for (auto &op : ops) dialects.insert(op.dialectName);

  OS += "namespace mini_mlir {\n\n";

  for (auto &dialect : dialects) {
    OS += "namespace " + dialect + " {\n\n";

    for (auto &op : ops) {
      if (op.dialectName != dialect) continue;
      emitOpCreate(op, OS);
    }

    OS += "} // namespace " + dialect + "\n\n";
  }

  OS += "} // namespace mini_mlir\n";
}

// ---------------------------------------------------------------------------
// Public entry points
// ---------------------------------------------------------------------------

void EmitMLIRDialectDecls(const RecordKeeper &Records, std::string &OS) {
  auto ops = collectOps(Records);
  emitDecls(ops, OS);
}

void EmitMLIRDialectDefs(const RecordKeeper &Records, std::string &OS) {
  auto ops = collectOps(Records);
  emitDefs(ops, OS);
}

// ---------------------------------------------------------------------------
// Combined dialect + op declaration / definition
// ---------------------------------------------------------------------------

static std::string getDialectClassName(const std::string &dialectName) {
  std::string cls = dialectName;
  cls[0] = toupper(cls[0]);
  cls += "Dialect";
  return cls;
}

static void emitDialectAndOpDecls(const std::vector<Record *> &dialects,
                                  const std::vector<OpDescriptor> &ops,
                                  std::string &OS) {
  if (dialects.empty() && ops.empty()) return;

  std::string guard = "MINI_MLIR_DIALECTS_GEN_H";
  std::set<std::string> allDialectNames;
  for (auto *d : dialects)
    allDialectNames.insert(d->getValueAsString("name"));
  for (auto &op : ops)
    allDialectNames.insert(op.dialectName);

  OS += "//===- TableGen'erated MLIR dialect + op declarations";
  OS += " --------------------*- C++ -*-===//\n";
  OS += "#ifndef " + guard + "\n";
  OS += "#define " + guard + "\n\n";
  OS += "#include \"mini_mlir/IR/Dialect.h\"\n";
  OS += "#include \"mini_mlir/IR/Operation.h\"\n";
  OS += "#include \"mini_mlir/IR/Types.h\"\n";
  OS += "#include \"mini_mlir/IR/Value.h\"\n";
  OS += "#include \"mini_mlir/IR/Attributes.h\"\n\n";
  OS += "namespace mini_mlir {\n\n";

  // Dialect class declarations
  for (auto *dialect : dialects) {
    std::string dName = dialect->getValueAsString("name");
    std::string dCls  = getDialectClassName(dName);
    std::string summary = dialect->getValueAsString("summary");

    OS += "//===----------------------------------------------------------------------===//\n";
    OS += "// " + dCls + "\n";
    OS += "//===----------------------------------------------------------------------===//\n\n";
    OS += "/// " + (summary.empty() ? dCls + " - " + dName + " dialect" : summary) + "\n";
    OS += "class " + dCls + " : public Dialect {\n";
    OS += "public:\n";
    OS += "  explicit " + dCls + "(MLIRContext *context);\n\n";
    OS += "  static StringRef getDialectNamespace() { return \"" + dName + "\"; }\n\n";
    OS += "  /// Print an operation in this dialect.\n";
    OS += "  void printOperation(Operation *op, raw_ostream &os) const override;\n\n";
    OS += "  /// Verify an operation in this dialect.\n";
    OS += "  bool verifyOperation(Operation *op) const override;\n";
    OS += "};\n\n";
  }

  // Op class declarations (grouped by dialect namespace)
  OS += "//===----------------------------------------------------------------------===//\n";
  OS += "// Operation wrapper classes\n";
  OS += "//===----------------------------------------------------------------------===//\n\n";

  for (auto &dName : allDialectNames) {
    bool hasOps = false;
    for (auto &op : ops)
      if (op.dialectName == dName) { hasOps = true; break; }
    if (!hasOps) continue;

    OS += "namespace " + dName + " {\n\n";
    for (auto &op : ops) {
      if (op.dialectName != dName) continue;
      emitOpClass(op, OS);
    }
    OS += "} // namespace " + dName + "\n\n";
  }

  OS += "} // namespace mini_mlir\n";
  OS += "#endif // " + guard + "\n";
}

static void emitDialectAndOpDefs(const std::vector<Record *> &dialects,
                                 const std::vector<OpDescriptor> &ops,
                                 std::string &OS) {
  if (dialects.empty() && ops.empty()) return;

  OS += "//===- TableGen'erated MLIR dialect + op definitions";
  OS += " ---------------------*- C++ -*-===//\n";
  OS += "#include \"mini_mlir/IR/Context.h\"\n";
  OS += "#include \"mini_mlir/IR/Types.h\"\n";
  OS += "#include \"mini_mlir/IR/Attributes.h\"\n\n";

  // Include the generated dialect headers
  OS += "#include \"mini_mlir/Dialect/" + (dialects.empty()
    ? std::string(ops.begin()->dialectName) : dialects[0]->getValueAsString("name"))
    + "/" + (dialects.empty()
    ? getDialectClassName(ops.begin()->dialectName) : getDialectClassName(dialects[0]->getValueAsString("name"))) + ".h\"\n\n";

  OS += "namespace mini_mlir {\n\n";

  // Dialect constructors
  for (auto *dialect : dialects) {
    std::string dName = dialect->getValueAsString("name");
    std::string dCls  = getDialectClassName(dName);
    OS += dCls + "::" + dCls + "(MLIRContext *context)\n";
    OS += "    : Dialect(getDialectNamespace(), context) {\n";
    OS += "}\n\n";

    OS += "void " + dCls + "::printOperation(Operation *op, raw_ostream &os) const {\n";
    // Default dispatch based on operation name
    OS += "  // TODO: auto-generated print dispatch\n";
    OS += "  StringRef name = op->getName();\n";
    OS += "  (void)name;\n";
    OS += "  op->print(os);\n";
    OS += "}\n\n";

    OS += "bool " + dCls + "::verifyOperation(Operation *op) const {\n";
    OS += "  // TODO: auto-generated verify dispatch\n";
    OS += "  return true;\n";
    OS += "}\n\n";
  }

  // Op create() implementations
  std::set<std::string> dialectNames;
  for (auto &op : ops) dialectNames.insert(op.dialectName);
  for (auto &dName : dialectNames) {
    OS += "namespace " + dName + " {\n\n";
    for (auto &op : ops) {
      if (op.dialectName != dName) continue;
      emitOpCreate(op, OS);
    }
    OS += "} // namespace " + dName + "\n\n";
  }

  OS += "} // namespace mini_mlir\n";
}

void EmitMLIRDialectAndOpDecls(const RecordKeeper &Records,
                                std::string &OS) {
  auto dialects = collectDialects(Records);
  auto ops = collectOps(Records);
  emitDialectAndOpDecls(dialects, ops, OS);
}

void EmitMLIRDialectAndOpDefs(const RecordKeeper &Records,
                               std::string &OS) {
  auto dialects = collectDialects(Records);
  auto ops = collectOps(Records);
  emitDialectAndOpDefs(dialects, ops, OS);
}

} // end namespace tblgen
