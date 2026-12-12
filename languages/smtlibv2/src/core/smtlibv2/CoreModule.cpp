// Installs the services of the smtlibv2 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "smtlibv2/CoreServices.hpp"
#include "smtlibv2/validation/Smtlibv2Validator.hpp"
#include "smtlibv2/generated/Smtlibv2/Module.hpp"

namespace smtlibv2 {

void install_core_module(Smtlibv2CoreServices& services) {
  smtlibv2::generated::Smtlibv2::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace smtlibv2
