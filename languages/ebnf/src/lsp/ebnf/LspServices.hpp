// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ebnf/CoreServices.hpp"

namespace ebnf {

struct EbnfSharedServices : EbnfSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct EbnfServices final
    : cursiv::LspServicesFor<EbnfCoreServices, EbnfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ebnf
