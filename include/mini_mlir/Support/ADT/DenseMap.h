//===- DenseMap.h - Dense Hash Map ------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines DenseMap, a high-performance hash map implementation.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_ADT_DENSEMAP_H
#define MINI_MLIR_SUPPORT_ADT_DENSEMAP_H

#include "../Platform.h"
#include "StringRef.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// DenseMapInfo - Trait class for customizing hash map behavior
//===----------------------------------------------------------------------===//

/// Default implementation of DenseMapInfo.
template <typename T>
struct DenseMapInfo {
  static inline T getEmptyKey() {
    if constexpr (std::is_pointer_v<T>) {
      return reinterpret_cast<T>(static_cast<intptr_t>(-1));
    } else if constexpr (std::is_integral_v<T>) {
      return static_cast<T>(-1);
    } else {
      static_assert(sizeof(T) == 0, "DenseMapInfo not specialized for this type");
    }
  }

  static inline T getTombstoneKey() {
    if constexpr (std::is_pointer_v<T>) {
      return reinterpret_cast<T>(static_cast<intptr_t>(-2));
    } else if constexpr (std::is_integral_v<T>) {
      return static_cast<T>(-2);
    } else {
      static_assert(sizeof(T) == 0, "DenseMapInfo not specialized for this type");
    }
  }

  static inline std::size_t getHashValue(const T& value) {
    return std::hash<T>{}(value);
  }

  static inline bool isEqual(const T& lhs, const T& rhs) {
    return lhs == rhs;
  }
};

/// Specialization for StringRef.
template <>
struct DenseMapInfo<StringRef> {
  static inline StringRef getEmptyKey() {
    return StringRef(reinterpret_cast<const char*>(~static_cast<uintptr_t>(0)), 0);
  }

  static inline StringRef getTombstoneKey() {
    return StringRef(reinterpret_cast<const char*>(~static_cast<uintptr_t>(1)), 0);
  }

  static inline std::size_t getHashValue(StringRef value) {
    return StringRefHash{}(value);
  }

  static inline bool isEqual(StringRef lhs, StringRef rhs) {
    if (rhs.data() == getEmptyKey().data())
      return lhs.data() == getEmptyKey().data();
    if (rhs.data() == getTombstoneKey().data())
      return lhs.data() == getTombstoneKey().data();
    return lhs.equals(rhs);
  }
};

//===----------------------------------------------------------------------===//
// DenseMapPair - The pair stored in the DenseMap
//===----------------------------------------------------------------------===//

template <typename KeyT, typename ValueT>
struct DenseMapPair {
  KeyT first;
  ValueT second;

  DenseMapPair() : first(), second() {}
  DenseMapPair(const KeyT& key, const ValueT& value) : first(key), second(value) {}
  DenseMapPair(KeyT&& key, ValueT&& value)
      : first(std::move(key)), second(std::move(value)) {}

  KeyT& getFirst() { return first; }
  const KeyT& getFirst() const { return first; }
  ValueT& getSecond() { return second; }
  const ValueT& getSecond() const { return second; }
};

//===----------------------------------------------------------------------===//
// DenseMap
//===----------------------------------------------------------------------===//

/// DenseMap - A high-performance hash map.
template <typename KeyT, typename ValueT, typename KeyInfoT = DenseMapInfo<KeyT>>
class DenseMap {
  using PairT = DenseMapPair<KeyT, ValueT>;
  using BucketT = PairT;

  static constexpr std::size_t kInitialSize = 64;
  static constexpr float kGrowFactor = 0.75f;

  BucketT* buckets_;
  std::size_t numBuckets_;
  std::size_t numEntries_;
  std::size_t numTombstones_;

public:
  using key_type = KeyT;
  using mapped_type = ValueT;
  using value_type = PairT;
  using size_type = std::size_t;
  using reference = PairT&;
  using const_reference = const PairT&;
  using pointer = PairT*;
  using const_pointer = const PairT*;

  //===--------------------------------------------------------------------===//
  // Iterators
  //===--------------------------------------------------------------------===//

  class iterator {
  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = PairT;
    using difference_type = std::ptrdiff_t;
    using pointer = PairT*;
    using reference = PairT&;

    BucketT* ptr_;
    BucketT* end_;

    void advancePastEmptyBuckets() {
      const key_type empty = KeyInfoT::getEmptyKey();
      const key_type tombstone = KeyInfoT::getTombstoneKey();
      while (ptr_ != end_ && (KeyInfoT::isEqual(ptr_->first, empty) ||
                              KeyInfoT::isEqual(ptr_->first, tombstone))) {
        ++ptr_;
      }
    }

  public:
    iterator() : ptr_(nullptr), end_(nullptr) {}
    iterator(BucketT* ptr, BucketT* end) : ptr_(ptr), end_(end) {
      advancePastEmptyBuckets();
    }

    reference operator*() const { return *ptr_; }
    pointer operator->() const { return ptr_; }

    iterator& operator++() {
      ++ptr_;
      advancePastEmptyBuckets();
      return *this;
    }

    iterator operator++(int) {
      iterator tmp = *this;
      ++*this;
      return tmp;
    }

    bool operator==(const iterator& other) const { return ptr_ == other.ptr_; }
    bool operator!=(const iterator& other) const { return ptr_ != other.ptr_; }
  };

  class const_iterator {
  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = const PairT;
    using difference_type = std::ptrdiff_t;
    using pointer = const PairT*;
    using reference = const PairT&;

    const BucketT* ptr_;
    const BucketT* end_;

    void advancePastEmptyBuckets() {
      const key_type empty = KeyInfoT::getEmptyKey();
      const key_type tombstone = KeyInfoT::getTombstoneKey();
      while (ptr_ != end_ && (KeyInfoT::isEqual(ptr_->first, empty) ||
                              KeyInfoT::isEqual(ptr_->first, tombstone))) {
        ++ptr_;
      }
    }

  public:
    const_iterator() : ptr_(nullptr), end_(nullptr) {}
    const_iterator(const BucketT* ptr, const BucketT* end) : ptr_(ptr), end_(end) {
      advancePastEmptyBuckets();
    }
    const_iterator(const iterator& it) : ptr_(it.ptr_), end_(it.end_) {}

    reference operator*() const { return *ptr_; }
    pointer operator->() const { return ptr_; }

    const_iterator& operator++() {
      ++ptr_;
      advancePastEmptyBuckets();
      return *this;
    }

    const_iterator operator++(int) {
      const_iterator tmp = *this;
      ++*this;
      return tmp;
    }

    bool operator==(const const_iterator& other) const { return ptr_ == other.ptr_; }
    bool operator!=(const const_iterator& other) const { return ptr_ != other.ptr_; }
  };

  //===--------------------------------------------------------------------===//
  // Constructors and Destructor
  //===--------------------------------------------------------------------===//

  DenseMap() : buckets_(nullptr), numBuckets_(0), numEntries_(0), numTombstones_(0) {
    init(kInitialSize);
  }

  explicit DenseMap(std::size_t initialSize)
      : buckets_(nullptr), numBuckets_(0), numEntries_(0), numTombstones_(0) {
    init(std::max(kInitialSize, initialSize));
  }

  DenseMap(const DenseMap& other)
      : buckets_(nullptr), numBuckets_(0), numEntries_(0), numTombstones_(0) {
    init(other.numBuckets_);
    copyFrom(other);
  }

  DenseMap(DenseMap&& other) noexcept
      : buckets_(other.buckets_), numBuckets_(other.numBuckets_),
        numEntries_(other.numEntries_), numTombstones_(other.numTombstones_) {
    other.buckets_ = nullptr;
    other.numBuckets_ = 0;
    other.numEntries_ = 0;
    other.numTombstones_ = 0;
  }

  DenseMap(std::initializer_list<std::pair<KeyT, ValueT>> list) : DenseMap() {
    for (const auto& item : list) {
      insert(item);
    }
  }

  ~DenseMap() { destroy(); }

  DenseMap& operator=(const DenseMap& other) {
    if (this != &other) {
      destroy();
      init(other.numBuckets_);
      copyFrom(other);
    }
    return *this;
  }

  DenseMap& operator=(DenseMap&& other) noexcept {
    if (this != &other) {
      destroy();
      buckets_ = other.buckets_;
      numBuckets_ = other.numBuckets_;
      numEntries_ = other.numEntries_;
      numTombstones_ = other.numTombstones_;
      other.buckets_ = nullptr;
      other.numBuckets_ = 0;
      other.numEntries_ = 0;
      other.numTombstones_ = 0;
    }
    return *this;
  }

  //===--------------------------------------------------------------------===//
  // Iterators
  //===--------------------------------------------------------------------===//

  iterator begin() { return iterator(buckets_, buckets_ + numBuckets_); }
  iterator end() { return iterator(buckets_ + numBuckets_, buckets_ + numBuckets_); }
  const_iterator begin() const { return const_iterator(buckets_, buckets_ + numBuckets_); }
  const_iterator end() const { return const_iterator(buckets_ + numBuckets_, buckets_ + numBuckets_); }
  const_iterator cbegin() const { return begin(); }
  const_iterator cend() const { return end(); }

  //===--------------------------------------------------------------------===//
  // Capacity
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool empty() const { return numEntries_ == 0; }
  [[nodiscard]] size_type size() const { return numEntries_; }
  [[nodiscard]] size_type capacity() const { return numBuckets_; }

  //===--------------------------------------------------------------------===//
  // Modifiers
  //===--------------------------------------------------------------------===//

  void clear() {
    if (numEntries_ == 0 && numTombstones_ == 0) return;

    const key_type empty = KeyInfoT::getEmptyKey();
    for (std::size_t i = 0; i < numBuckets_; ++i) {
      if (!KeyInfoT::isEqual(buckets_[i].first, empty)) {
        buckets_[i].first = empty;
        buckets_[i].second = ValueT();
      }
    }
    numEntries_ = 0;
    numTombstones_ = 0;
  }

  /// Insert a key-value pair. Returns (iterator, true) if inserted,
  /// (iterator, false) if already exists.
  std::pair<iterator, bool> insert(const std::pair<KeyT, ValueT>& pair) {
    return tryEmplace(pair.first, pair.second);
  }

  std::pair<iterator, bool> insert(std::pair<KeyT, ValueT>&& pair) {
    return tryEmplace(std::move(pair.first), std::move(pair.second));
  }

  /// Insert or assign a key-value pair.
  template <typename V>
  std::pair<iterator, bool> insert_or_assign(const KeyT& key, V&& value) {
    auto result = tryEmplace(key, std::forward<V>(value));
    if (!result.second) {
      result.first->second = std::forward<V>(value);
    }
    return result;
  }

  /// Try to emplace a key-value pair. Returns (iterator, true) if inserted,
  /// (iterator, false) if already exists.
  template <typename... Args>
  std::pair<iterator, bool> tryEmplace(KeyT key, Args&&... args) {
    const key_type empty = KeyInfoT::getEmptyKey();
    const key_type tombstone = KeyInfoT::getTombstoneKey();

    // Grow if needed
    if (shouldGrow()) {
      grow();
    }

    // Find the bucket
    std::size_t bucket = findBucket(key);
    BucketT* b = buckets_ + bucket;

    // Check if key already exists
    if (!KeyInfoT::isEqual(b->first, empty) && !KeyInfoT::isEqual(b->first, tombstone)) {
      return std::make_pair(iterator(b, buckets_ + numBuckets_), false);
    }

    // Insert new entry
    if (KeyInfoT::isEqual(b->first, tombstone)) {
      --numTombstones_;
    }
    b->first = std::move(key);
    ::new (&b->second) ValueT(std::forward<Args>(args)...);
    ++numEntries_;

    return std::make_pair(iterator(b, buckets_ + numBuckets_), true);
  }

  /// Find a key. Returns end() if not found.
  iterator find(const KeyT& key) {
    if (empty()) return end();

    const key_type empty = KeyInfoT::getEmptyKey();
    const key_type tombstone = KeyInfoT::getTombstoneKey();

    std::size_t bucket = findBucket(key);
    BucketT* b = buckets_ + bucket;

    if (KeyInfoT::isEqual(b->first, empty) || KeyInfoT::isEqual(b->first, tombstone)) {
      return end();
    }
    return iterator(b, buckets_ + numBuckets_);
  }

  const_iterator find(const KeyT& key) const {
    return const_cast<DenseMap*>(this)->find(key);
  }

  /// Count the number of occurrences of a key (0 or 1).
  size_type count(const KeyT& key) const { return find(key) != end() ? 1 : 0; }

  /// Check if the map contains a key.
  bool contains(const KeyT& key) const { return find(key) != end(); }

  /// Access an element. Inserts a default-constructed value if not found.
  ValueT& operator[](const KeyT& key) {
    auto result = tryEmplace(key);
    return result.first->second;
  }

  ValueT& operator[](KeyT&& key) {
    auto result = tryEmplace(std::move(key));
    return result.first->second;
  }

  /// Access an element. Throws if not found.
  ValueT& at(const KeyT& key) {
    auto it = find(key);
    if (it == end()) {
      throw std::out_of_range("DenseMap::at: key not found");
    }
    return it->second;
  }

  const ValueT& at(const KeyT& key) const {
    return const_cast<DenseMap*>(this)->at(key);
  }

  /// Erase a key.
  bool erase(const KeyT& key) {
    auto it = find(key);
    if (it == end()) return false;
    erase(it);
    return true;
  }

  void erase(iterator it) {
    BucketT* b = &*it;
    const key_type tombstone = KeyInfoT::getTombstoneKey();

    b->first = tombstone;
    b->second = ValueT();
    --numEntries_;
    ++numTombstones_;
  }

  /// Reserve capacity for at least n elements.
  void reserve(std::size_t n) {
    if (n > numBuckets_ * kGrowFactor) {
      grow(n);
    }
  }

private:
  void init(std::size_t size) {
    numBuckets_ = size;
    numEntries_ = 0;
    numTombstones_ = 0;
    buckets_ = static_cast<BucketT*>(std::calloc(numBuckets_, sizeof(BucketT)));

    const key_type empty = KeyInfoT::getEmptyKey();
    for (std::size_t i = 0; i < numBuckets_; ++i) {
      buckets_[i].first = empty;
    }
  }

  void destroy() {
    if (buckets_) {
      const key_type empty = KeyInfoT::getEmptyKey();
      const key_type tombstone = KeyInfoT::getTombstoneKey();

      for (std::size_t i = 0; i < numBuckets_; ++i) {
        if (!KeyInfoT::isEqual(buckets_[i].first, empty) &&
            !KeyInfoT::isEqual(buckets_[i].first, tombstone)) {
          buckets_[i].first.~KeyT();
          buckets_[i].second.~ValueT();
        }
      }
      std::free(buckets_);
      buckets_ = nullptr;
    }
  }

  void copyFrom(const DenseMap& other) {
    const key_type empty = KeyInfoT::getEmptyKey();
    const key_type tombstone = KeyInfoT::getTombstoneKey();

    for (std::size_t i = 0; i < other.numBuckets_; ++i) {
      if (!KeyInfoT::isEqual(other.buckets_[i].first, empty) &&
          !KeyInfoT::isEqual(other.buckets_[i].first, tombstone)) {
        insert(std::make_pair(other.buckets_[i].first, other.buckets_[i].second));
      }
    }
  }

  [[nodiscard]] bool shouldGrow() const {
    return numEntries_ + numTombstones_ >= numBuckets_ * kGrowFactor;
  }

  void grow(std::size_t minSize = 0) {
    std::size_t newSize = numBuckets_ * 2;
    if (newSize < minSize) newSize = minSize;
    if (newSize < kInitialSize) newSize = kInitialSize;

    BucketT* oldBuckets = buckets_;
    std::size_t oldNumBuckets = numBuckets_;

    init(newSize);

    // Move entries from old buckets
    const key_type empty = KeyInfoT::getEmptyKey();
    const key_type tombstone = KeyInfoT::getTombstoneKey();

    for (std::size_t i = 0; i < oldNumBuckets; ++i) {
      if (!KeyInfoT::isEqual(oldBuckets[i].first, empty) &&
          !KeyInfoT::isEqual(oldBuckets[i].first, tombstone)) {
        tryEmplace(std::move(oldBuckets[i].first), std::move(oldBuckets[i].second));
      }
    }

    std::free(oldBuckets);
    numTombstones_ = 0;
  }

  [[nodiscard]] std::size_t findBucket(const KeyT& key) const {
    const key_type empty = KeyInfoT::getEmptyKey();
    const key_type tombstone = KeyInfoT::getTombstoneKey();

    std::size_t hash = KeyInfoT::getHashValue(key);
    std::size_t bucket = hash & (numBuckets_ - 1);

    std::size_t probeCount = 1;
    std::size_t firstTombstone = numBuckets_;

    while (true) {
      const key_type& bucketKey = buckets_[bucket].first;

      if (KeyInfoT::isEqual(bucketKey, key)) {
        return bucket;
      }

      if (KeyInfoT::isEqual(bucketKey, empty)) {
        return firstTombstone < numBuckets_ ? firstTombstone : bucket;
      }

      if (KeyInfoT::isEqual(bucketKey, tombstone) && firstTombstone >= numBuckets_) {
        firstTombstone = bucket;
      }

      // Quadratic probing
      bucket = (bucket + probeCount) & (numBuckets_ - 1);
      ++probeCount;
    }
  }
};

//===----------------------------------------------------------------------===//
// DenseSet
//===----------------------------------------------------------------------===//

/// DenseSet - A high-performance hash set.
template <typename ValueT, typename ValueInfoT = DenseMapInfo<ValueT>>
class DenseSet {
  using MapT = DenseMap<ValueT, char, ValueInfoT>;
  MapT map_;

public:
  using key_type = ValueT;
  using value_type = ValueT;
  using size_type = std::size_t;

  class const_iterator {
  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = ValueT;
    using difference_type = std::ptrdiff_t;
    using pointer = const ValueT*;
    using reference = const ValueT&;

  private:
    typename MapT::const_iterator it_;

  public:
    const_iterator() = default;
    explicit const_iterator(typename MapT::const_iterator it) : it_(it) {}

    reference operator*() const { return it_->first; }
    pointer operator->() const { return &it_->first; }

    const_iterator& operator++() { ++it_; return *this; }
    const_iterator operator++(int) { auto tmp = *this; ++it_; return tmp; }

    bool operator==(const const_iterator& other) const { return it_ == other.it_; }
    bool operator!=(const const_iterator& other) const { return it_ != other.it_; }
  };

  using iterator = const_iterator;

  DenseSet() = default;
  explicit DenseSet(std::size_t initialSize) : map_(initialSize) {}
  DenseSet(std::initializer_list<ValueT> list) {
    for (const auto& item : list) {
      insert(item);
    }
  }

  iterator begin() const { return iterator(map_.begin()); }
  iterator end() const { return iterator(map_.end()); }

  [[nodiscard]] bool empty() const { return map_.empty(); }
  [[nodiscard]] size_type size() const { return map_.size(); }

  void clear() { map_.clear(); }

  std::pair<iterator, bool> insert(const ValueT& value) {
    auto result = map_.tryEmplace(value);
    return std::make_pair(iterator(result.first), result.second);
  }

  std::pair<iterator, bool> insert(ValueT&& value) {
    auto result = map_.tryEmplace(std::move(value));
    return std::make_pair(iterator(result.first), result.second);
  }

  iterator find(const ValueT& value) const { return iterator(map_.find(value)); }
  size_type count(const ValueT& value) const { return map_.count(value); }
  bool contains(const ValueT& value) const { return map_.contains(value); }

  bool erase(const ValueT& value) { return map_.erase(value); }

  void reserve(std::size_t n) { map_.reserve(n); }
};

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_ADT_DENSEMAP_H
