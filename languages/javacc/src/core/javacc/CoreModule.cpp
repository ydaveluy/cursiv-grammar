// Installs the services of the javacc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "javacc/CoreServices.hpp"
#include "javacc/UnicodeEscapeTranslator.hpp"
#include "javacc/generated/Javacc/Module.hpp"
#include "javacc/references/JavaccScopeComputation.hpp"
#include "javacc/references/JavaccScopeProvider.hpp"
#include "javacc/validation/JavaccDocumentValidator.hpp"
#include "javacc/validation/JavaccValidator.hpp"

namespace javacc {

void install_core_module(JavaccCoreServices& services) {
  javacc::generated::Javacc::installGeneratedModule(services);
  services.sourceTranslator = std::make_unique<UnicodeEscapeTranslator>();
  services.scopeComputation =
      std::make_unique<JavaccScopeComputation>(services);
  services.scopeProvider = std::make_unique<JavaccScopeProvider>(services);
  services.documentValidator =
      std::make_unique<JavaccDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace javacc
