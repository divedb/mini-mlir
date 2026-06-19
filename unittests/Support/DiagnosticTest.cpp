//===- DiagnosticTest.cpp - Diagnostic Unit Tests ---------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Support/SourceLocation.h"
#include "mini_mlir/Support/SourceMgr.h"
#include "mini_mlir/Support/Diagnostic.h"
#include "mini_mlir/Support/DiagnosticEngine.h"

#include <sstream>
#include <string>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// SourceLocation Tests
//===----------------------------------------------------------------------===//

class SourceLocationTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(SourceLocationTest, UnknownLocation) {
  Location loc = Location::getUnknown();

  EXPECT_TRUE(loc.isUnknown());
  EXPECT_FALSE(loc.isValid());
  EXPECT_EQ(loc.getFilename(), "");
  EXPECT_EQ(loc.getLine(), 0u);
  EXPECT_EQ(loc.getColumn(), 0u);
}

TEST_F(SourceLocationTest, FileLineColLocation) {
  Location loc = Location::getFileLineCol("test.mlir", 10, 5);

  EXPECT_FALSE(loc.isUnknown());
  EXPECT_TRUE(loc.isValid());
  EXPECT_EQ(loc.getFilename(), "test.mlir");
  EXPECT_EQ(loc.getLine(), 10u);
  EXPECT_EQ(loc.getColumn(), 5u);
}

TEST_F(SourceLocationTest, LocationComparison) {
  Location loc1 = Location::getFileLineCol("test.mlir", 10, 5);
  Location loc2 = Location::getFileLineCol("test.mlir", 10, 5);
  Location loc3 = Location::getFileLineCol("test.mlir", 11, 5);
  Location unknown1 = Location::getUnknown();
  Location unknown2 = Location::getUnknown();

  EXPECT_EQ(loc1, loc2);
  EXPECT_NE(loc1, loc3);
  EXPECT_EQ(unknown1, unknown2);
  EXPECT_NE(loc1, unknown1);
}

TEST_F(SourceLocationTest, LocationStreamOutput) {
  std::ostringstream oss;

  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  oss << loc;
  EXPECT_EQ(oss.str(), "test.mlir:10:5");

  std::ostringstream oss2;
  Location unknown = Location::getUnknown();
  oss2 << unknown;
  EXPECT_EQ(oss2.str(), "<unknown>");
}

//===----------------------------------------------------------------------===//
// SourceMgr Tests
//===----------------------------------------------------------------------===//

class SourceMgrTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(SourceMgrTest, AddBuffer) {
  SourceMgr sm;
  SourceMgr::BufferID id = sm.addNewSourceBuffer("hello world\nline 2\n", "test.mlir");

  EXPECT_EQ(id, 0u);
  EXPECT_EQ(sm.getNumBuffers(), 1u);

  const SourceBuffer* buf = sm.getBuffer(id);
  ASSERT_NE(buf, nullptr);
  EXPECT_EQ(buf->getBuffer(), "hello world\nline 2\n");
  EXPECT_EQ(buf->getBufferIdentifier(), "test.mlir");
}

TEST_F(SourceMgrTest, GetLineAndColumn) {
  SourceMgr sm;
  sm.addNewSourceBuffer("hello world\nline 2\nline 3\n", "test.mlir");

  // Test first line
  SMLoc loc1 = sm.getSMLoc(0, 0);
  auto [line1, col1] = sm.getLineAndColumn(loc1);
  EXPECT_EQ(line1, 1u);
  EXPECT_EQ(col1, 1u);

  // Test second line
  SMLoc loc2 = sm.getSMLoc(0, 12);  // After "hello world\n"
  auto [line2, col2] = sm.getLineAndColumn(loc2);
  EXPECT_EQ(line2, 2u);
  EXPECT_EQ(col2, 1u);

  // Test third line, middle
  SMLoc loc3 = sm.getSMLoc(0, 20);  // "line 2\nl" (the 'l' in 'line 3')
  auto [line3, col3] = sm.getLineAndColumn(loc3);
  EXPECT_EQ(line3, 3u);
  EXPECT_EQ(col3, 2u);
}

TEST_F(SourceMgrTest, GetSourceLine) {
  SourceMgr sm;
  sm.addNewSourceBuffer("hello world\nline 2\nline 3\n", "test.mlir");

  EXPECT_EQ(sm.getSourceLine(0, 1), "hello world");
  EXPECT_EQ(sm.getSourceLine(0, 2), "line 2");
  EXPECT_EQ(sm.getSourceLine(0, 3), "line 3");
}

TEST_F(SourceMgrTest, GetLocation) {
  SourceMgr sm;
  sm.addNewSourceBuffer("hello world\nline 2\n", "test.mlir");

  SMLoc loc = sm.getSMLoc(0, 12);  // Start of second line
  Location mlirLoc = sm.getLocation(loc);

  EXPECT_FALSE(mlirLoc.isUnknown());
  EXPECT_EQ(mlirLoc.getFilename(), "test.mlir");
  EXPECT_EQ(mlirLoc.getLine(), 2u);
  EXPECT_EQ(mlirLoc.getColumn(), 1u);
}

//===----------------------------------------------------------------------===//
// Diagnostic Tests
//===----------------------------------------------------------------------===//

class DiagnosticTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(DiagnosticTest, BasicDiagnostic) {
  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  Diagnostic diag(DiagnosticSeverity::Error, loc, "test error message");

  EXPECT_EQ(diag.getSeverity(), DiagnosticSeverity::Error);
  EXPECT_EQ(diag.getLocation(), loc);
  EXPECT_EQ(diag.getMessage(), "test error message");
  EXPECT_TRUE(diag.isError());
}

TEST_F(DiagnosticTest, DiagnosticStreaming) {
  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  Diagnostic diag(DiagnosticSeverity::Warning, loc);

  diag << "warning" << " " << "message";

  EXPECT_EQ(diag.getMessage(), "warning message");
}

TEST_F(DiagnosticTest, AttachNote) {
  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  Diagnostic diag(DiagnosticSeverity::Error, loc, "error");

  diag.attachNote("this is a note");

  EXPECT_EQ(diag.getNotes().size(), 1u);
  EXPECT_EQ(diag.getNotes()[0].second, "this is a note");
}

//===----------------------------------------------------------------------===//
// DiagnosticEngine Tests
//===----------------------------------------------------------------------===//

class DiagnosticEngineTest : public ::testing::Test {
protected:
  void SetUp() override {
    // Create a fresh engine for each test
    engine_ = std::make_unique<DiagnosticEngine>();
  }

  void TearDown() override {
    engine_.reset();
  }

  std::unique_ptr<DiagnosticEngine> engine_;
};

TEST_F(DiagnosticEngineTest, EmitError) {
  std::ostringstream oss;
  auto consumer = std::make_unique<StreamDiagnosticConsumer>(oss, false);
  engine_->clearConsumers();
  engine_->addConsumer(std::move(consumer));

  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  engine_->emitError(loc, "test error");

  std::string output = oss.str();
  EXPECT_TRUE(output.find("test.mlir:10:5") != std::string::npos);
  EXPECT_TRUE(output.find("error") != std::string::npos);
  EXPECT_TRUE(output.find("test error") != std::string::npos);
}

TEST_F(DiagnosticEngineTest, CountingConsumer) {
  auto counter = std::make_unique<CountingDiagnosticConsumer>();
  CountingDiagnosticConsumer* counterPtr = counter.get();
  engine_->clearConsumers();
  engine_->addConsumer(std::move(counter));

  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  engine_->emitError(loc, "error 1");
  engine_->emitError(loc, "error 2");
  engine_->emitWarning(loc, "warning 1");
  engine_->emitNote(loc, "note 1");

  EXPECT_EQ(counterPtr->getNumErrors(), 2u);
  EXPECT_EQ(counterPtr->getNumWarnings(), 1u);
  EXPECT_EQ(counterPtr->getNumNotes(), 1u);
}

TEST_F(DiagnosticEngineTest, InFlightDiagnostic) {
  std::ostringstream oss;
  auto consumer = std::make_unique<StreamDiagnosticConsumer>(oss, false);
  engine_->clearConsumers();
  engine_->addConsumer(std::move(consumer));

  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  {
    auto diag = engine_->emitError(loc);
    diag << "in-flight error";
    // Diagnostic is emitted when diag goes out of scope
  }

  std::string output = oss.str();
  EXPECT_TRUE(output.find("in-flight error") != std::string::npos);
}

TEST_F(DiagnosticEngineTest, InFlightDiagnosticAbandon) {
  std::ostringstream oss;
  auto consumer = std::make_unique<StreamDiagnosticConsumer>(oss, false);
  engine_->clearConsumers();
  engine_->addConsumer(std::move(consumer));

  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  {
    auto diag = engine_->emitError(loc);
    diag << "abandoned error";
    diag.abandon();  // Don't report this diagnostic
  }

  std::string output = oss.str();
  EXPECT_TRUE(output.empty());
}

TEST_F(DiagnosticEngineTest, DiagnosticHandler) {
  std::ostringstream oss;
  auto consumer = std::make_unique<StreamDiagnosticConsumer>(oss, false);
  engine_->clearConsumers();
  engine_->addConsumer(std::move(consumer));

  // Add a handler that suppresses all warnings
  engine_->pushHandler([](const Diagnostic& diag) -> bool {
    return diag.getSeverity() == DiagnosticSeverity::Warning;
  });

  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  engine_->emitWarning(loc, "suppressed warning");
  engine_->emitError(loc, "visible error");

  std::string output = oss.str();
  EXPECT_TRUE(output.find("suppressed warning") == std::string::npos);
  EXPECT_TRUE(output.find("visible error") != std::string::npos);

  engine_->popHandler();
}

//===----------------------------------------------------------------------===//
// Diagnostic Utilities Tests
//===----------------------------------------------------------------------===//

class DiagnosticUtilitiesTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(DiagnosticUtilitiesTest, FormatLocation) {
  Location loc = Location::getFileLineCol("test.mlir", 10, 5);
  std::string formatted = formatLocation(loc);
  EXPECT_EQ(formatted, "test.mlir:10:5");

  Location unknown = Location::getUnknown();
  std::string formattedUnknown = formatLocation(unknown);
  EXPECT_EQ(formattedUnknown, "<unknown>");
}
