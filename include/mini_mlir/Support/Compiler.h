//===- Compiler.h - Compiler Support Utilities ------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file provides compiler support utilities including:
// - Type traits
// - Concept constraints
// - Utility templates
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_COMPILER_H
#define MINI_MLIR_SUPPORT_COMPILER_H

#include "Platform.h"

#include <type_traits>
#include <concepts>
#include <utility>
#include <functional>
#include <memory>
#include <optional>
#include <variant>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// C++20 Concept Definitions
//===----------------------------------------------------------------------===//

/// Concept for types that can be hashed
template <typename T>
concept Hashable = requires(T a) {
  { std::hash<T>{}(a) } -> std::convertible_to<std::size_t>;
};

/// Concept for types that can be compared for equality
template <typename T>
concept EqualityComparable = requires(T a, T b) {
  { a == b } -> std::convertible_to<bool>;
  { a != b } -> std::convertible_to<bool>;
};

/// Concept for types that can be ordered
template <typename T>
concept Comparable = EqualityComparable<T> && requires(T a, T b) {
  { a < b }  -> std::convertible_to<bool>;
  { a > b }  -> std::convertible_to<bool>;
  { a <= b } -> std::convertible_to<bool>;
  { a >= b } -> std::convertible_to<bool>;
};

/// Concept for types that are copyable
template <typename T>
concept Copyable = std::copyable<T>;

/// Concept for types that are movable
template <typename T>
concept Movable = std::movable<T>;

/// Concept for container-like types
template <typename T>
concept Container = requires(T c) {
  typename T::value_type;
  typename T::iterator;
  typename T::const_iterator;
  { c.begin() } -> std::same_as<typename T::iterator>;
  { c.end() } -> std::same_as<typename T::iterator>;
  { c.cbegin() } -> std::same_as<typename T::const_iterator>;
  { c.cend() } -> std::same_as<typename T::const_iterator>;
  { c.size() } -> std::convertible_to<std::size_t>;
};

/// Concept for range types
template <typename T>
concept Range = std::ranges::range<T>;

//===----------------------------------------------------------------------===//
// Type Traits
//===----------------------------------------------------------------------===//

/// Type trait to detect if a type is a pointer
template <typename T>
struct is_pointer : std::is_pointer<T> {};

template <typename T>
inline constexpr bool is_pointer_v = is_pointer<T>::value;

/// Type trait to detect if a type is a reference
template <typename T>
struct is_reference : std::is_reference<T> {};

template <typename T>
inline constexpr bool is_reference_v = is_reference<T>::value;

/// Type trait to remove cv-qualifiers and references
template <typename T>
struct remove_cvref {
  using type = std::remove_cv_t<std::remove_reference_t<T>>;
};

template <typename T>
using remove_cvref_t = typename remove_cvref<T>::type;

/// Type trait to detect if T is one of the Types...
template <typename T, typename... Types>
struct is_one_of : std::disjunction<std::is_same<T, Types>...> {};

template <typename T, typename... Types>
inline constexpr bool is_one_of_v = is_one_of<T, Types...>::value;

/// Type trait to get the Nth type from a pack
template <std::size_t N, typename... Types>
struct nth_type {
  static_assert(N < sizeof...(Types), "Index out of bounds");
};

template <typename First, typename... Rest>
struct nth_type<0, First, Rest...> {
  using type = First;
};

template <std::size_t N, typename First, typename... Rest>
struct nth_type<N, First, Rest...> : nth_type<N - 1, Rest...> {};

template <std::size_t N, typename... Types>
using nth_type_t = typename nth_type<N, Types...>::type;

/// Type trait to check if all Types satisfy a predicate
template <template <typename> class Pred, typename... Types>
struct all_of : std::conjunction<Pred<Types>...> {};

template <template <typename> class Pred, typename... Types>
inline constexpr bool all_of_v = all_of<Pred, Types...>::value;

/// Type trait to check if any Type satisfies a predicate
template <template <typename> class Pred, typename... Types>
struct any_of : std::disjunction<Pred<Types>...> {};

template <template <typename> class Pred, typename... Types>
inline constexpr bool any_of_v = any_of<Pred, Types...>::value;

//===----------------------------------------------------------------------===//
// Function Traits
//===----------------------------------------------------------------------===//

/// Type trait to extract function signature information
template <typename T>
struct function_traits;

// Specialization for function pointers
template <typename R, typename... Args>
struct function_traits<R(*)(Args...)> {
  using return_type = R;
  using args_tuple = std::tuple<Args...>;
  static constexpr std::size_t arity = sizeof...(Args);

  template <std::size_t N>
  using arg_type = nth_type_t<N, Args...>;
};

// Specialization for member function pointers
template <typename C, typename R, typename... Args>
struct function_traits<R(C::*)(Args...)> {
  using class_type = C;
  using return_type = R;
  using args_tuple = std::tuple<Args...>;
  static constexpr std::size_t arity = sizeof...(Args);

  template <std::size_t N>
  using arg_type = nth_type_t<N, Args...>;
};

// Specialization for const member function pointers
template <typename C, typename R, typename... Args>
struct function_traits<R(C::*)(Args...) const> {
  using class_type = C;
  using return_type = R;
  using args_tuple = std::tuple<Args...>;
  static constexpr std::size_t arity = sizeof...(Args);

  template <std::size_t N>
  using arg_type = nth_type_t<N, Args...>;
};

// Specialization for callable objects (lambdas, etc.)
template <typename T>
struct function_traits : function_traits<decltype(&T::operator())> {};

//===----------------------------------------------------------------------===//
// Utility Templates
//===----------------------------------------------------------------------===//

/// Non-constructible base class - prevents instantiation
class NonConstructible {
  NonConstructible() = delete;
  ~NonConstructible() = delete;
  NonConstructible(const NonConstructible&) = delete;
  NonConstructible& operator=(const NonConstructible&) = delete;
};

/// Non-copyable base class
class NonCopyable {
protected:
  NonCopyable() = default;
  ~NonCopyable() = default;
  NonCopyable(const NonCopyable&) = delete;
  NonCopyable& operator=(const NonCopyable&) = delete;
  NonCopyable(NonCopyable&&) = default;
  NonCopyable& operator=(NonCopyable&&) = default;
};

/// Non-movable base class
class NonMovable {
protected:
  NonMovable() = default;
  ~NonMovable() = default;
  NonMovable(const NonMovable&) = default;
  NonMovable& operator=(const NonMovable&) = default;
  NonMovable(NonMovable&&) = delete;
  NonMovable& operator=(NonMovable&&) = delete;
};

/// Non-copyable and non-movable base class
class NonTransferable : public NonCopyable, public NonMovable {
protected:
  NonTransferable() = default;
  ~NonTransferable() = default;
};

/// Utility to get the type ID of a type
template <typename T>
struct TypeID {
  using type = T;

  static void* getId() {
    static char id;
    return &id;
  }
};

/// Runtime type information wrapper
class TypeInfo {
public:
  TypeInfo() : id_(nullptr), name_("unknown") {}

  template <typename T>
  static TypeInfo get() {
    return TypeInfo(TypeID<T>::getId(), typeid(T).name());
  }

  void* getId() const { return id_; }
  const char* getName() const { return name_; }

  bool operator==(const TypeInfo& other) const { return id_ == other.id_; }
  bool operator!=(const TypeInfo& other) const { return id_ != other.id_; }
  bool operator<(const TypeInfo& other) const { return id_ < other.id_; }

private:
  TypeInfo(void* id, const char* name) : id_(id), name_(name) {}

  void* id_;
  const char* name_;
};

//===----------------------------------------------------------------------===//
// Scope Guard
//===----------------------------------------------------------------------===//

/// A scope guard that executes a function on destruction
template <typename F>
class ScopeGuard {
public:
  explicit ScopeGuard(F&& func) : func_(std::forward<F>(func)), active_(true) {}

  ScopeGuard(ScopeGuard&& other) noexcept
      : func_(std::move(other.func_)), active_(other.active_) {
    other.active_ = false;
  }

  ~ScopeGuard() {
    if (active_) {
      func_();
    }
  }

  void dismiss() { active_ = false; }

  // Non-copyable
  ScopeGuard(const ScopeGuard&) = delete;
  ScopeGuard& operator=(const ScopeGuard&) = delete;

private:
  F func_;
  bool active_;
};

/// Helper to create a scope guard with type deduction
template <typename F>
ScopeGuard<F> makeScopeGuard(F&& func) {
  return ScopeGuard<F>(std::forward<F>(func));
}

//===----------------------------------------------------------------------===//
// Tag Types
//===----------------------------------------------------------------------===//

/// Empty struct used as a tag for constructors
struct ConstructTag {};

/// Tag for default construction
struct DefaultConstruct {};

/// Tag for value initialization
struct ValueInitialize {};

/// Tag for empty/none values
struct EmptyTag {};
struct NoneTag {};

/// Tag for in-place construction
struct InPlaceTag {};
inline constexpr InPlaceTag inPlace{};

//===----------------------------------------------------------------------===//
// Index Sequence Utilities
//===----------------------------------------------------------------------===//

/// Compile-time for loop using index sequence
template <std::size_t... Is, typename F>
constexpr void forEach(std::index_sequence<Is...>, F&& f) {
  (f(std::integral_constant<std::size_t, Is>{}), ...);
}

/// Compile-time for loop from 0 to N
template <std::size_t N, typename F>
constexpr void forEach(F&& f) {
  forEach(std::make_index_sequence<N>{}, std::forward<F>(f));
}

//===----------------------------------------------------------------------===//
// Cast Utilities
//===----------------------------------------------------------------------===//

/// Safe cast with debug assertions
template <typename To, typename From>
To cast(From&& from) {
  MINI_MLIR_ASSERT(dynamic_cast<To>(&from) != nullptr,
                   "Invalid cast");
  return static_cast<To>(std::forward<From>(from));
}

/// Safe pointer cast with debug assertions
template <typename To, typename From>
To* dyn_cast(From* from) {
  return dynamic_cast<To*>(from);
}

/// Safe pointer cast that returns null on failure
template <typename To, typename From>
To* dyn_cast_or_null(From* from) {
  if (!from) return nullptr;
  return dynamic_cast<To*>(from);
}

/// Checked cast that returns nullptr if the type doesn't match
template <typename To, typename From>
To* isa_and_cast(From* from) {
  if (!from) return nullptr;
  return dyn_cast<To>(from);
}

/// Check if a pointer is of a specific type
template <typename To, typename From>
bool isa(From* from) {
  return dyn_cast<To>(from) != nullptr;
}

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_COMPILER_H
