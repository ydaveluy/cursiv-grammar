// Installs the services of the amazonstateslanguage language: first the parser
// and the other services generated from the grammar, then your own, such as the
// validation checks.

#include "amazonstateslanguage/CoreServices.hpp"
#include "amazonstateslanguage/generated/AmazonStatesLanguage/Module.hpp"
#include "amazonstateslanguage/validation/AmazonStatesLanguageValidator.hpp"

namespace amazonstateslanguage {

void install_core_module(AmazonStatesLanguageCoreServices& services) {
  amazonstateslanguage::generated::AmazonStatesLanguage::installGeneratedModule(
      services);
  register_validation_checks(services);
}

}  // namespace amazonstateslanguage
