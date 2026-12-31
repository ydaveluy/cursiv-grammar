// Installs the services of the amazonstateslanguage language: first the parser
// and the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "amazonstateslanguage/CoreServices.hpp"
#include "amazonstateslanguage/generated/AmazonStatesLanguage/Module.hpp"
#include "amazonstateslanguage/references/AmazonStatesLanguageScopeProvider.hpp"
#include "amazonstateslanguage/validation/AmazonStatesLanguageValidator.hpp"

namespace amazonstateslanguage {

void install_core_module(AmazonStatesLanguageCoreServices& services) {
  amazonstateslanguage::generated::AmazonStatesLanguage::installGeneratedModule(
      services);
  services.scopeProvider =
      std::make_unique<AmazonStatesLanguageScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace amazonstateslanguage
