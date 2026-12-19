// Installs the services of the amazonstateslanguageintrinsicfunctions language:
// first the parser and the other services generated from the grammar, then your
// own, such as the validation checks.

#include "amazonstateslanguageintrinsicfunctions/CoreServices.hpp"
#include "amazonstateslanguageintrinsicfunctions/generated/AmazonStatesLanguageIntrinsicFunctions/Module.hpp"
#include "amazonstateslanguageintrinsicfunctions/validation/AmazonStatesLanguageIntrinsicFunctionsValidator.hpp"

namespace amazonstateslanguageintrinsicfunctions {

void install_core_module(
    AmazonStatesLanguageIntrinsicFunctionsCoreServices& services) {
  amazonstateslanguageintrinsicfunctions::generated::
      AmazonStatesLanguageIntrinsicFunctions::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace amazonstateslanguageintrinsicfunctions
