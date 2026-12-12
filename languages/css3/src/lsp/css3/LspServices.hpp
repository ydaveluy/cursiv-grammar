// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "css3/CoreServices.hpp"

namespace css3 {

struct Css3SharedServices : Css3SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Css3Services final
    : cursiv::LspServicesFor<Css3CoreServices, Css3SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace css3
