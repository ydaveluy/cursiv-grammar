// Installs the services of the vhdl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "vhdl/CoreServices.hpp"
#include "vhdl/generated/Vhdl/Module.hpp"
#include "vhdl/validation/VhdlValidator.hpp"

namespace vhdl {

void install_core_module(VhdlCoreServices& services) {
  vhdl::generated::Vhdl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace vhdl
