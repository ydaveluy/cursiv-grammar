// Installs the services of the vmf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "vmf/CoreServices.hpp"
#include "vmf/generated/Vmf/Module.hpp"
#include "vmf/validation/VmfValidator.hpp"

namespace vmf {

void install_core_module(VmfCoreServices& services) {
  vmf::generated::Vmf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace vmf
