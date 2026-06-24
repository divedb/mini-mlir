//===- Result.h - Result Type for Error Handling ----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file provides a Result type similar to Rust's Result<T, E> for
// functional error handling without exceptions.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_RESULT_H
#define MINI_MLIR_SUPPORT_RESULT_H

#include "Platform.h"
#include "Compiler.h"

#include <variant>
#include <optional>
#include <utility>
#include <type_traits>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Success and Failure Tags
//===----------------------------------------------------------------------===//

// Forward declaration
template <typename E>
class Failure;

/// Tag type for successful results (non-void)
template <typename T>
class Success {
public:
  template <typename U = T>
    requires std::constructible_from<T, U&&>
  explicit constexpr Success(U&& value) : value_(std::forward<U>(value)) {}

  constexpr T&& takeValue() && { return std::move(value_); }
  constexpr const T& getValue() const& { return value_; }
  constexpr T& getValue() & { return value_; }

private:
  T value_;
};

/// Specialization for void success type
template <>
class Success<void> {
public:
  constexpr Success() = default;
};

/// Deduction guide for Success
template <typename T>
Success(T) -> Success<T>;

/// Tag type for failure results
template <typename E>
class Failure {
public:
  template <typename U = E>
    requires std::constructible_from<E, U&&>
  explicit constexpr Failure(U&& error) : error_(std::forward<U>(error)) {}

  constexpr E&& takeError() && { return std::move(error_); }
  constexpr const E& getError() const& { return error_; }
  constexpr E& getError() & { return error_; }

private:
  E error_;
};

/// Deduction guide for Failure
template <typename E>
Failure(E) -> Failure<E>;

//===----------------------------------------------------------------------===//
// Result<T, E>
//===----------------------------------------------------------------------===//

/// A result type that can hold either a success value or an error
template <typename T, typename E = std::string>
class Result {
public:
  using ValueType = T;
  using ErrorType = E;

  /// Construct from a success value
  template <typename U = T>
    requires std::constructible_from<T, U&&>
  constexpr Result(Success<T> success) : data_(std::in_place_index<0>, std::move(success).takeValue()) {}

  /// Construct from a failure error
  template <typename U = E>
    requires std::constructible_from<E, U&&>
  constexpr Result(Failure<E> failure) : data_(std::in_place_index<1>, std::move(failure).takeError()) {}

  /// Check if this result is a success
  [[nodiscard]] constexpr bool isSuccess() const { return data_.index() == 0; }

  /// Check if this result is a failure
  [[nodiscard]] constexpr bool isFailure() const { return data_.index() == 1; }

  /// Bool conversion - true if success
  [[nodiscard]] constexpr explicit operator bool() const { return isSuccess(); }

  /// Get the success value (undefined if failure)
  [[nodiscard]] constexpr T& getValue() & {
    MINI_MLIR_ASSERT(isSuccess(), "Cannot get value from failure");
    return std::get<0>(data_);
  }

  [[nodiscard]] constexpr const T& getValue() const& {
    MINI_MLIR_ASSERT(isSuccess(), "Cannot get value from failure");
    return std::get<0>(data_);
  }

  [[nodiscard]] constexpr T&& takeValue() && {
    MINI_MLIR_ASSERT(isSuccess(), "Cannot take value from failure");
    return std::get<0>(std::move(data_));
  }

  /// Get the error (undefined if success)
  [[nodiscard]] constexpr E& getError() & {
    MINI_MLIR_ASSERT(isFailure(), "Cannot get error from success");
    return std::get<1>(data_);
  }

  [[nodiscard]] constexpr const E& getError() const& {
    MINI_MLIR_ASSERT(isFailure(), "Cannot get error from success");
    return std::get<1>(data_);
  }

  [[nodiscard]] constexpr E&& takeError() && {
    MINI_MLIR_ASSERT(isFailure(), "Cannot take error from success");
    return std::get<1>(std::move(data_));
  }

  /// Get the value or a default
  template <typename U>
  [[nodiscard]] constexpr T getValueOr(U&& defaultValue) const& {
    return isSuccess() ? getValue() : static_cast<T>(std::forward<U>(defaultValue));
  }

  template <typename U>
  [[nodiscard]] constexpr T getValueOr(U&& defaultValue) && {
    return isSuccess() ? std::move(*this).takeValue()
                       : static_cast<T>(std::forward<U>(defaultValue));
  }

  /// Map the success value to a new type
  template <typename F>
    requires std::invocable<F, T>
  constexpr auto map(F&& f) & -> Result<std::invoke_result_t<F, T>, E> {
    if (isSuccess()) {
      return Success(std::forward<F>(f)(getValue()));
    }
    return Failure(std::get<1>(std::move(data_)));
  }

  template <typename F>
    requires std::invocable<F, T>
  constexpr auto map(F&& f) const& -> Result<std::invoke_result_t<F, T>, E> {
    if (isSuccess()) {
      return Success(std::forward<F>(f)(getValue()));
    }
    return Failure(std::get<1>(data_));
  }

  template <typename F>
    requires std::invocable<F, T>
  constexpr auto map(F&& f) && -> Result<std::invoke_result_t<F, T>, E> {
    if (isSuccess()) {
      return Success(std::forward<F>(f)(std::move(*this).takeValue()));
    }
    return Failure(std::get<1>(std::move(data_)));
  }

  /// Map the error to a new type
  template <typename F>
    requires std::invocable<F, E>
  constexpr auto mapError(F&& f) -> Result<T, std::invoke_result_t<F, E>> {
    if (isFailure()) {
      return Failure(std::forward<F>(f)(takeError()));
    }
    return Success(std::move(*this).takeValue());
  }

  /// Chain operations that return Results
  template <typename F>
    requires std::invocable<F, T>
  constexpr auto andThen(F&& f) & -> std::invoke_result_t<F, T> {
    if (isSuccess()) {
      return std::forward<F>(f)(getValue());
    }
    return Failure(std::get<1>(std::move(data_)));
  }

  template <typename F>
    requires std::invocable<F, T>
  constexpr auto andThen(F&& f) && -> std::invoke_result_t<F, T> {
    if (isSuccess()) {
      return std::forward<F>(f)(std::move(*this).takeValue());
    }
    return Failure(std::get<1>(std::move(data_)));
  }

private:
  std::variant<T, E> data_;
};

//===----------------------------------------------------------------------===//
// Specialization for void success type
//===----------------------------------------------------------------------===//

/// Specialization for void success type (unit type)
template <typename E>
class Result<void, E> {
public:
  using ValueType = void;
  using ErrorType = E;

  /// Construct a successful result
  constexpr Result(Success<void>) : data_(std::monostate{}) {}

  /// Construct a failure result
  template <typename U = E>
    requires std::constructible_from<E, U&&>
  constexpr Result(Failure<E> failure) : data_(std::move(failure).takeError()) {}

  [[nodiscard]] constexpr bool isSuccess() const {
    return std::holds_alternative<std::monostate>(data_);
  }

  [[nodiscard]] constexpr bool isFailure() const { return !isSuccess(); }

  [[nodiscard]] constexpr explicit operator bool() const { return isSuccess(); }

  [[nodiscard]] constexpr E& getError() & {
    MINI_MLIR_ASSERT(isFailure(), "Cannot get error from success");
    return std::get<E>(data_);
  }

  [[nodiscard]] constexpr const E& getError() const& {
    MINI_MLIR_ASSERT(isFailure(), "Cannot get error from success");
    return std::get<E>(data_);
  }

  [[nodiscard]] constexpr E&& takeError() && {
    MINI_MLIR_ASSERT(isFailure(), "Cannot take error from success");
    return std::get<E>(std::move(data_));
  }

private:
  std::variant<std::monostate, E> data_;
};

//===----------------------------------------------------------------------===//
// LogicalResult - Simplified result type for MLIR-style operations
//===----------------------------------------------------------------------===//

/// A simple result type that indicates success or failure with an optional message
class LogicalResult {
public:
  /// Create a success result
  static constexpr LogicalResult success() { return LogicalResult(true); }

  /// Create a failure result
  static constexpr LogicalResult failure() { return LogicalResult(false); }

  /// Check if this is a success
  [[nodiscard]] constexpr bool succeeded() const { return success_; }

  /// Check if this is a failure
  [[nodiscard]] constexpr bool failed() const { return !success_; }

  /// Bool conversion
  [[nodiscard]] constexpr explicit operator bool() const { return success_; }

private:
  constexpr explicit LogicalResult(bool success) : success_(success) {}
  bool success_;
};

/// Convenience functions
inline constexpr LogicalResult success() { return LogicalResult::success(); }
inline constexpr LogicalResult failure() { return LogicalResult::failure(); }

/// Check if a logical result is success
inline constexpr bool succeeded(LogicalResult result) { return result.succeeded(); }

/// Check if a logical result is failure
inline constexpr bool failed(LogicalResult result) { return result.failed(); }

//===----------------------------------------------------------------------===//
// Helper Macros
//===----------------------------------------------------------------------===//

/// Macro to return failure if an expression fails
#define MINI_MLIR_RETURN_IF_FAILED(expr)   \
  do {                                     \
    if (auto _result = (expr); _result.failed()) { \
      return _result;                      \
    }                                      \
  } while (false)

/// Macro to assign a result or return failure
#define MINI_MLIR_ASSIGN_OR_RETURN(var, expr) \
  auto _result_##var = (expr);                \
  if (_result_##var.failed()) {               \
    return _result_##var;                     \
  }                                           \
  var = std::move(_result_##var).takeValue()

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_RESULT_H
