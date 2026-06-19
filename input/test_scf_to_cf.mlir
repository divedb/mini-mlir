func.func @simple_loop() -> i32 {
  %c0 = arith.constant 0 : i32
  %c1 = arith.constant 1 : i32
  %c10 = arith.constant 10 : i32
  %0 = scf.for %iv = %c1 to %c10 step %c1 iter_args(%arg = %c0) -> i32 {
    %1 = arith.addi %arg, %iv : i32
    scf.yield %1 : i32
  }
  func.return %0 : i32
}
