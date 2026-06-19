#pragma once

#include <memory>
#include <string>
#include <vector>
#include <set>

namespace tblgen {

class Record;
class RecordKeeper;

enum class RecTyKind {
  Bit,
  Bits,
  Int,
  String,
  List,
  Dag,
  Record
};

class RecTy {
public:
  RecTyKind Kind;
  RecTy(RecTyKind K) : Kind(K) {}
  virtual ~RecTy() = default;

  RecTyKind getKind() const { return Kind; }

  virtual std::string getAsString() const = 0;
  virtual bool typeIsConvertibleTo(const RecTy *RHS) const;
  virtual bool isComplete() const { return true; }

  bool isA(RecTyKind K) const { return Kind == K; }
  bool isBit() const { return isA(RecTyKind::Bit); }
  bool isBits() const { return isA(RecTyKind::Bits); }
  bool isInt() const { return isA(RecTyKind::Int); }
  bool isString() const { return isA(RecTyKind::String); }
  bool isList() const { return isA(RecTyKind::List); }
  bool isDag() const { return isA(RecTyKind::Dag); }
  bool isRecord() const { return isA(RecTyKind::Record); }
};

class BitRecTy : public RecTy {
public:
  BitRecTy() : RecTy(RecTyKind::Bit) {}
  static BitRecTy *get(RecordKeeper &RK);
  std::string getAsString() const override { return "bit"; }
  bool typeIsConvertibleTo(const RecTy *RHS) const override;
};

class BitsRecTy : public RecTy {
public:
  unsigned Size;
  BitsRecTy(unsigned Sz) : RecTy(RecTyKind::Bits), Size(Sz) {}
  static BitsRecTy *get(RecordKeeper &RK, unsigned Sz);
  std::string getAsString() const override;
  bool typeIsConvertibleTo(const RecTy *RHS) const override;
  unsigned getSize() const { return Size; }
};

class IntRecTy : public RecTy {
public:
  IntRecTy() : RecTy(RecTyKind::Int) {}
  static IntRecTy *get(RecordKeeper &RK);
  std::string getAsString() const override { return "int"; }
  bool typeIsConvertibleTo(const RecTy *RHS) const override;
};

class StringRecTy : public RecTy {
public:
  StringRecTy() : RecTy(RecTyKind::String) {}
  static StringRecTy *get(RecordKeeper &RK);
  std::string getAsString() const override { return "string"; }
  bool typeIsConvertibleTo(const RecTy *RHS) const override;
};

class ListRecTy : public RecTy {
public:
  const RecTy *ElementTy;
  ListRecTy(const RecTy *EltTy)
    : RecTy(RecTyKind::List), ElementTy(EltTy) {}
  static const ListRecTy *get(RecordKeeper &RK, const RecTy *EltTy);
  std::string getAsString() const override;
  const RecTy *getElementType() const { return ElementTy; }
  bool typeIsConvertibleTo(const RecTy *RHS) const override;
};

class DagRecTy : public RecTy {
public:
  DagRecTy() : RecTy(RecTyKind::Dag) {}
  static DagRecTy *get(RecordKeeper &RK);
  std::string getAsString() const override { return "dag"; }
  bool typeIsConvertibleTo(const RecTy *RHS) const override;
};

class RecordRecTy : public RecTy {
public:
  std::vector<Record *> Classes;
  RecordRecTy(Record *Class);
  RecordRecTy(std::vector<Record *> Classes);
  static RecordRecTy *get(RecordKeeper &RK, Record *Class);
  static RecordRecTy *get(RecordKeeper &RK, std::vector<Record *> Classes);
  std::string getAsString() const override;
  bool typeIsConvertibleTo(const RecTy *RHS) const override;
  bool isComplete() const override { return !Classes.empty(); }
  void addClass(Record *C);
  const std::vector<Record *> &getClasses() const { return Classes; }
};

} // end namespace tblgen
