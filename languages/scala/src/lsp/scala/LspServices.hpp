// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "scala/CoreServices.hpp"

namespace scala {

struct ScalaSharedServices : ScalaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ScalaServices final
    : cursiv::LspServicesFor<ScalaCoreServices, ScalaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace scala
