// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "dart2/CoreServices.hpp"

namespace dart2 {

struct Dart2SharedServices : Dart2SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Dart2Services final
    : cursiv::LspServicesFor<Dart2CoreServices, Dart2SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace dart2
