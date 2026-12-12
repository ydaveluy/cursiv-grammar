// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cobol85/CoreServices.hpp"

namespace cobol85 {

struct Cobol85SharedServices : Cobol85SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Cobol85Services final
    : cursiv::LspServicesFor<Cobol85CoreServices, Cobol85SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cobol85
