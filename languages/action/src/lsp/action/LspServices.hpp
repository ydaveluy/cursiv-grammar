// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "action/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace action {

struct ActionSharedServices : ActionSharedCoreServices,
                              cursiv::SharedLspServices {};

struct ActionServices final
    : cursiv::LspServicesFor<ActionCoreServices, ActionSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace action
