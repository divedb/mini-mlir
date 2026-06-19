# MiniMLIR Lit Configuration
# This file configures the LLVM lit test runner for MiniMLIR

import os
import sys

# Try to import lit
try:
    import lit.formats
    import lit.util
except ImportError:
    print("lit not found. Install with: pip install lit")
    sys.exit(1)

# Configuration
config.name = "MiniMLIR"
config.test_format = lit.formats.ShTest(True)

# Test source root
config.test_source_root = os.path.dirname(__file__)

# Test execution root (build directory)
config.test_exec_root = os.path.join(os.path.dirname(__file__), "..", "build")

# Substitutions
config.substitutions.append(("%mini-mlir-opt", os.path.join(config.test_exec_root, "bin", "mini-mlir-opt")))

# Features
config.available_features.add("minimlir")

# Timeout
config.timeout = 300
