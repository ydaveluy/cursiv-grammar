// Installs the services of the rfc1035 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "rfc1035/CoreServices.hpp"
#include "rfc1035/validation/Rfc1035Validator.hpp"
#include "rfc1035/generated/Rfc1035/Module.hpp"

namespace rfc1035 {

void install_core_module(Rfc1035CoreServices& services) {
  rfc1035::generated::Rfc1035::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace rfc1035
