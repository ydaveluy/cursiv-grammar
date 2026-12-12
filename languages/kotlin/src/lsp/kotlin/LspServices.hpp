// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "kotlin/CoreServices.hpp"

namespace kotlin {

struct KotlinSharedServices : KotlinSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct KotlinServices final
    : cursiv::LspServicesFor<KotlinCoreServices, KotlinSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace kotlin
