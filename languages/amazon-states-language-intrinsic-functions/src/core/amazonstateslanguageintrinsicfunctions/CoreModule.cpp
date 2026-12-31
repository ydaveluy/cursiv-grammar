// Installs the services of the amazonstateslanguageintrinsicfunctions language:
// first the parser and the other services generated from the grammar, then your
// own, such as the validation checks.

#include <memory>

#include "amazonstateslanguageintrinsicfunctions/CoreServices.hpp"
#include "amazonstateslanguageintrinsicfunctions/generated/AmazonStatesLanguageIntrinsicFunctions/Module.hpp"
#include "amazonstateslanguageintrinsicfunctions/validation/AmazonStatesLanguageIntrinsicFunctionsValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace amazonstateslanguageintrinsicfunctions {

void install_core_module(
    AmazonStatesLanguageIntrinsicFunctionsCoreServices& services) {
  amazonstateslanguageintrinsicfunctions::generated::
      AmazonStatesLanguageIntrinsicFunctions::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace amazonstateslanguageintrinsicfunctions
