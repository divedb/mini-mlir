module {
  func.func @main() -> i32 {
    %c42 = arith.constant 42 : i32
    %a = arith.addi %c42, %c42 : i32
    func.return %a : i32
  }
}
