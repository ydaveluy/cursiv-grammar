// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "fdo91/CoreServices.hpp"

namespace fdo91 {

struct Fdo91SharedServices : Fdo91SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Fdo91Services final
    : cursiv::LspServicesFor<Fdo91CoreServices, Fdo91SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace fdo91
