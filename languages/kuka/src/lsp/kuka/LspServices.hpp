// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "kuka/CoreServices.hpp"

namespace kuka {

struct KukaSharedServices : KukaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct KukaServices final
    : cursiv::LspServicesFor<KukaCoreServices, KukaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace kuka
