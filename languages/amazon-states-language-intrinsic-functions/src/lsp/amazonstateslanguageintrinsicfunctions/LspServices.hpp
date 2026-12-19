// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "amazonstateslanguageintrinsicfunctions/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace amazonstateslanguageintrinsicfunctions {

struct AmazonStatesLanguageIntrinsicFunctionsSharedServices
    : AmazonStatesLanguageIntrinsicFunctionsSharedCoreServices,
      cursiv::SharedLspServices {};

struct AmazonStatesLanguageIntrinsicFunctionsServices final
    : cursiv::LspServicesFor<
          AmazonStatesLanguageIntrinsicFunctionsCoreServices,
          AmazonStatesLanguageIntrinsicFunctionsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace amazonstateslanguageintrinsicfunctions
