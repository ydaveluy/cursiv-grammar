// Installs the services of the llvmir language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "llvmir/CoreServices.hpp"
#include "llvmir/generated/LlvmIr/Module.hpp"
#include "llvmir/validation/LlvmIrValidator.hpp"

namespace llvmir {

void install_core_module(LlvmIrCoreServices& services) {
  llvmir::generated::LlvmIr::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace llvmir
