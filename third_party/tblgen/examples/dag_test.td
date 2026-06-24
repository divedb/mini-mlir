//===- dag_test.td - DAG parsing test input ------------------*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file is a focused test input for third_party/tblgen DAG parsing.
// It covers typed dag fields, named operands, nested DAGs, and template
// arguments that carry DAG values.
//
//===----------------------------------------------------------------------===//

// DAG operators.
def add;
def mul;
def imm;
def reg;
def set;
def sequence;

// A simple instruction-selection style pattern container.
class Pat<dag source, dag result> {
  dag SourcePattern = source;
  dag ResultPattern = result;
}

// Basic named operands.
def NamedOperands {
  dag Expr = (add (reg "r0"):$lhs, (imm 42):$rhs);
}

// Nested DAG nodes.
def NestedExpression {
  dag Expr = (mul (add (reg "r1"), (imm 7)), (reg "r2"));
}

// DAG-valued template arguments.
def AddImmPattern : Pat<
  (add (reg "r0"):$input, (imm 1):$amount),
  (set (reg "r0"), (add (reg "r0"), (imm 1)))
>;

// Multi-argument DAG node, useful for checking argument ordering.
def SequenceExpression {
  dag Steps = (sequence
    (set (reg "r0"), (imm 0)),
    (set (reg "r1"), (add (reg "r0"), (imm 1))),
    (set (reg "r2"), (mul (reg "r1"), (imm 2)))
  );
}
