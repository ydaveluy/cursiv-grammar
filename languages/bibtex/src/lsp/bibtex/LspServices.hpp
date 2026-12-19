// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "bibtex/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace bibtex {

struct BibtexSharedServices : BibtexSharedCoreServices,
                              cursiv::SharedLspServices {};

struct BibtexServices final
    : cursiv::LspServicesFor<BibtexCoreServices, BibtexSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bibtex
