// Installs the services of the asn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "asn/CoreServices.hpp"
#include "asn/generated/Asn/Module.hpp"
#include "asn/validation/AsnValidator.hpp"

namespace asn {

void install_core_module(AsnCoreServices& services) {
  asn::generated::Asn::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace asn
