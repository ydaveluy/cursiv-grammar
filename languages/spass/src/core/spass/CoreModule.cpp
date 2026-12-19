// Installs the services of the spass language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "spass/CoreServices.hpp"
#include "spass/generated/Spass/Module.hpp"
#include "spass/validation/SpassValidator.hpp"

namespace spass {

void install_core_module(SpassCoreServices& services) {
  spass::generated::Spass::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace spass
