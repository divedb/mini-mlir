module {
  func.func @sum_up_to(%n: i32) -> i32 {
    %c0 = arith.constant 0 : i32
    %c1 = arith.constant 1 : i32
    %result = scf.for %i = %c1 to %n step %c1 iter_args(%sum = %c0) -> i32 {
      %new_sum = arith.addi %sum, %i : i32
      scf.yield %new_sum : i32
    }
    return %result : i32
  }

  func.func @main() -> i32 {
    %c10 = arith.constant 10 : i32
    %r = func.call @sum_up_to(%c10) : (i32) -> i32
    vector.print %r : i32
    return %r : i32
  }
}
