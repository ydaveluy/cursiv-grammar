// Installs the services of the evmbytecode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "evmbytecode/CoreServices.hpp"
#include "evmbytecode/generated/EvmBytecode/Module.hpp"
#include "evmbytecode/validation/EvmBytecodeValidator.hpp"

namespace evmbytecode {

void install_core_module(EvmBytecodeCoreServices& services) {
  evmbytecode::generated::EvmBytecode::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace evmbytecode
