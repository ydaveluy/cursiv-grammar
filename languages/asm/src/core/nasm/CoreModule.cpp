// Installs the services of the nasm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "nasm/CoreServices.hpp"
#include "nasm/validation/NasmValidator.hpp"
#include "nasm/generated/Nasm/Module.hpp"

namespace nasm {

void install_core_module(NasmCoreServices& services) {
  nasm::generated::Nasm::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace nasm
