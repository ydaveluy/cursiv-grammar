// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "swift/CoreServices.hpp"

namespace swift {

struct SwiftSharedServices : SwiftSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SwiftServices final
    : cursiv::LspServicesFor<SwiftCoreServices, SwiftSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace swift
