// Installs the services of the langium language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "langium/CoreServices.hpp"
#include "langium/generated/Langium/Module.hpp"
#include "langium/references/LangiumScopeComputation.hpp"
#include "langium/references/LangiumScopeProvider.hpp"
#include "langium/validation/LangiumDocumentValidator.hpp"
#include "langium/validation/LangiumValidator.hpp"

namespace langium {

void install_core_module(LangiumCoreServices& services) {
  langium::generated::Langium::installGeneratedModule(services);
  services.imports = std::make_unique<LangiumImports>(services);
  services.scopeComputation =
      std::make_unique<LangiumScopeComputation>(services);
  services.scopeProvider = std::make_unique<LangiumScopeProvider>(services);
  services.documentValidator =
      std::make_unique<LangiumDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace langium
