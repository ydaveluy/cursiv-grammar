// Installs the services of the asn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "asn/CoreServices.hpp"
#include "asn/generated/Asn/Module.hpp"
#include "asn/references/AsnScopeComputation.hpp"
#include "asn/references/AsnScopeProvider.hpp"
#include "asn/validation/AsnDocumentValidator.hpp"
#include "asn/validation/AsnValidator.hpp"

namespace asn {

void install_core_module(AsnCoreServices& services) {
  asn::generated::Asn::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<AsnScopeComputation>(services);
  services.scopeProvider = std::make_unique<AsnScopeProvider>(services);
  services.documentValidator = std::make_unique<AsnDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace asn
