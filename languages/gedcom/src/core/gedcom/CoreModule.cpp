// Installs the services of the gedcom language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "gedcom/CoreServices.hpp"
#include "gedcom/generated/Gedcom/Module.hpp"
#include "gedcom/references/GedcomScopeProvider.hpp"
#include "gedcom/validation/GedcomDocumentValidator.hpp"
#include "gedcom/validation/GedcomValidator.hpp"

namespace gedcom {

void install_core_module(GedcomCoreServices& services) {
  gedcom::generated::Gedcom::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<GedcomScopeProvider>(services);
  services.documentValidator =
      std::make_unique<GedcomDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace gedcom
