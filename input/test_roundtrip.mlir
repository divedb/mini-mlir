module {
  // Test all arith ops
  func.func @arith_ops(%a: i32, %b: i32, %c: f64) -> i32 {
    %0 = arith.addi %a, %b : i32
    %1 = arith.subi %a, %b : i32
    %2 = arith.muli %a, %b : i32
    %3 = arith.divi %a, %b : i32
    %4 = arith.addf %c, %c : f64
    %5 = arith.cmpi "slt" %a, %b : i32
    %c42 = arith.constant 42 : i32
    func.return %c42 : i32
  }

  // Test scf.for with iter_args
  func.func @scf_loop() -> i32 {
    %c0 = arith.constant 0 : i32
    %c1 = arith.constant 1 : i32
    %c10 = arith.constant 10 : i32
    %0 = scf.for %iv = %c1 to %c10 step %c1 iter_args(%arg = %c0) -> i32 {
      %1 = arith.addi %arg, %iv : i32
      scf.yield %1 : i32
    }
    func.return %0 : i32
  }

  // Test cf.assert
  func.func @cf_assert(%cond: i1) {
    cf.assert %cond, "condition should be true"
    func.return
  }

  // Test vector.print
  func.func @vector_print(%val: f64) {
    vector.print %val : f64
    func.return
  }

  // Test func.call
  func.func @caller() -> i32 {
    %c1 = arith.constant 1 : i32
    %c2 = arith.constant 2 : i32
    %r = func.call @add(%c1, %c2) : (i32, i32) -> i32
    func.return %r : i32
  }

  func.func @add(%a: i32, %b: i32) -> i32 {
    %0 = arith.addi %a, %b : i32
    func.return %0 : i32
  }
}
