//===- ResultTest.cpp - Result Type Tests -----------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Support/Result.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// LogicalResult Tests
//===----------------------------------------------------------------------===//

TEST(LogicalResultTest, BasicOperations) {
  auto succ = success();
  auto fail = failure();

  EXPECT_TRUE(succ.succeeded());
  EXPECT_FALSE(succ.failed());
  EXPECT_TRUE(static_cast<bool>(succ));

  EXPECT_FALSE(fail.succeeded());
  EXPECT_TRUE(fail.failed());
  EXPECT_FALSE(static_cast<bool>(fail));
}

TEST(LogicalResultTest, FromFunction) {
  auto returnSuccess = []() -> LogicalResult { return success(); };
  auto returnFailure = []() -> LogicalResult { return failure(); };

  EXPECT_TRUE(returnSuccess().succeeded());
  EXPECT_TRUE(returnFailure().failed());
}

//===----------------------------------------------------------------------===//
// Result<T, E> Tests
//===----------------------------------------------------------------------===//

TEST(ResultTest, SuccessValue) {
  Result<int> result(Success(42));

  EXPECT_TRUE(result.isSuccess());
  EXPECT_FALSE(result.isFailure());
  EXPECT_TRUE(static_cast<bool>(result));
  EXPECT_EQ(result.getValue(), 42);
}

TEST(ResultTest, FailureValue) {
  Result<int, std::string> result(Failure<std::string>("error message"));

  EXPECT_FALSE(result.isSuccess());
  EXPECT_TRUE(result.isFailure());
  EXPECT_FALSE(static_cast<bool>(result));
  EXPECT_EQ(result.getError(), "error message");
}

TEST(ResultTest, GetValueOr) {
  Result<int, std::string> success(Success(42));
  Result<int, std::string> failure(Failure<std::string>("error"));

  EXPECT_EQ(success.getValueOr(0), 42);
  EXPECT_EQ(failure.getValueOr(0), 0);
}

TEST(ResultTest, TakeValue) {
  Result<std::unique_ptr<int>> result(Success(std::make_unique<int>(42)));

  auto value = std::move(result).takeValue();
  EXPECT_NE(value, nullptr);
  EXPECT_EQ(*value, 42);
}

TEST(ResultTest, Map) {
  Result<int> result(Success(5));

  auto mapped = result.map([](int x) { return x * 2; });

  EXPECT_TRUE(mapped.isSuccess());
  EXPECT_EQ(mapped.getValue(), 10);
}

TEST(ResultTest, MapOnFailure) {
  Result<int, std::string> result(Failure<std::string>("error"));

  auto mapped = result.map([](int x) { return x * 2; });

  EXPECT_TRUE(mapped.isFailure());
  EXPECT_EQ(mapped.getError(), "error");
}

TEST(ResultTest, AndThen) {
  Result<int> result(Success(5));

  auto chained = result.andThen([](int x) -> Result<std::string> {
    return Success(std::to_string(x));
  });

  EXPECT_TRUE(chained.isSuccess());
  EXPECT_EQ(chained.getValue(), "5");
}

TEST(ResultTest, AndThenFailure) {
  Result<int> result(Success(5));

  auto chained = result.andThen([](int) -> Result<std::string> {
    return Failure<std::string>("failed in chain");
  });

  EXPECT_TRUE(chained.isFailure());
  EXPECT_EQ(chained.getError(), "failed in chain");
}

//===----------------------------------------------------------------------===//
// Result<void, E> Tests
//===----------------------------------------------------------------------===//

TEST(ResultVoidTest, Success) {
  Result<void, std::string> result(Success<void>{});

  EXPECT_TRUE(result.isSuccess());
  EXPECT_FALSE(result.isFailure());
  EXPECT_TRUE(static_cast<bool>(result));
}

TEST(ResultVoidTest, Failure) {
  Result<void, std::string> result(Failure<std::string>("error"));

  EXPECT_FALSE(result.isSuccess());
  EXPECT_TRUE(result.isFailure());
  EXPECT_FALSE(static_cast<bool>(result));
  EXPECT_EQ(result.getError(), "error");
}

//===----------------------------------------------------------------------===//
// Helper Macros Tests
//===----------------------------------------------------------------------===//

TEST(ResultMacroTest, ReturnIfFailed) {
  auto testFunc = []() -> LogicalResult {
    MINI_MLIR_RETURN_IF_FAILED(failure());
    return success();
  };

  EXPECT_TRUE(testFunc().failed());
}

TEST(ResultMacroTest, ReturnIfFailedPassThrough) {
  auto testFunc = []() -> LogicalResult {
    MINI_MLIR_RETURN_IF_FAILED(success());
    return success();
  };

  EXPECT_TRUE(testFunc().succeeded());
}
