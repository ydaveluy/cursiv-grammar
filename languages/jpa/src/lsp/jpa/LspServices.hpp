// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "jpa/CoreServices.hpp"

namespace jpa {

struct JpaSharedServices : JpaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JpaServices final
    : cursiv::LspServicesFor<JpaCoreServices, JpaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace jpa
