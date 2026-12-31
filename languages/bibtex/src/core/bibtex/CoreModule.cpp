// Installs the services of the bibtex language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bibtex/CoreServices.hpp"
#include "bibtex/generated/Bibtex/Module.hpp"
#include "bibtex/references/BibtexScopeComputation.hpp"
#include "bibtex/references/BibtexScopeProvider.hpp"
#include "bibtex/validation/BibtexDocumentValidator.hpp"
#include "bibtex/validation/BibtexValidator.hpp"

namespace bibtex {

void install_core_module(BibtexCoreServices& services) {
  bibtex::generated::Bibtex::installGeneratedModule(services);
  services.scopeComputation =
      std::make_unique<BibtexScopeComputation>(services);
  services.scopeProvider = std::make_unique<BibtexScopeProvider>(services);
  services.documentValidator =
      std::make_unique<BibtexDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace bibtex
