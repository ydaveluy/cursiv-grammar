// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "amazonstateslanguage/CoreServices.hpp"

namespace amazonstateslanguage {

struct AmazonStatesLanguageSharedServices : AmazonStatesLanguageSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AmazonStatesLanguageServices final
    : cursiv::LspServicesFor<AmazonStatesLanguageCoreServices, AmazonStatesLanguageSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace amazonstateslanguage
