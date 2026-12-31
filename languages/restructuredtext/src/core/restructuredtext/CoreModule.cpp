// Installs the services of the restructuredtext language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "restructuredtext/CoreServices.hpp"
#include "restructuredtext/generated/Restructuredtext/Module.hpp"
#include "restructuredtext/references/RestructuredtextScopeComputation.hpp"
#include "restructuredtext/references/RestructuredtextScopeProvider.hpp"
#include "restructuredtext/validation/RestructuredtextDocumentValidator.hpp"
#include "restructuredtext/validation/RestructuredtextValidator.hpp"

namespace restructuredtext {

void install_core_module(RestructuredtextCoreServices& services) {
  restructuredtext::generated::Restructuredtext::installGeneratedModule(
      services);
  services.scopeComputation =
      std::make_unique<RestructuredtextScopeComputation>(services);
  services.scopeProvider =
      std::make_unique<RestructuredtextScopeProvider>(services);
  services.documentValidator =
      std::make_unique<RestructuredtextDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace restructuredtext
