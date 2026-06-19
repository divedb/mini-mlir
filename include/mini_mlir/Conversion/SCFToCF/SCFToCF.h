#ifndef MINI_MLIR_CONVERSION_SCFTOCF_SCFTOCF_H
#define MINI_MLIR_CONVERSION_SCFTOCF_SCFTOCF_H

namespace mini_mlir {

class Module;
class MLIRContext;

/// Convert all scf.for operations in the module to cf.br/cf.cond_br.
bool convertSCFToCF(Module* module);

} // namespace mini_mlir

#endif
