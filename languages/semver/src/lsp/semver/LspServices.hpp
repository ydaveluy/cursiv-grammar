// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "semver/CoreServices.hpp"

namespace semver {

struct SemverSharedServices : SemverSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SemverServices final
    : cursiv::LspServicesFor<SemverCoreServices, SemverSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace semver
