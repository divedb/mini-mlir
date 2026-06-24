module {
  func.func @main() -> i32 {
    %c42 = arith.constant 42 : i32
    %c1 = arith.constant 1 : i32
    %c2 = arith.constant 2 : i32
    // test all arith ops for round-trip coverage
    %a = arith.addi %c1, %c2 : i32
    %b = arith.subi %a, %c1 : i32
    %r = arith.muli %b, %c2 : i32
    func.return %r : i32
  }
}
