// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "smalltalk/CoreServices.hpp"

namespace smalltalk {

struct SmalltalkSharedServices : SmalltalkSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SmalltalkServices final
    : cursiv::LspServicesFor<SmalltalkCoreServices, SmalltalkSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace smalltalk
