// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "bnf/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace bnf {

struct BnfSharedServices : BnfSharedCoreServices, cursiv::SharedLspServices {};

struct BnfServices final
    : cursiv::LspServicesFor<BnfCoreServices, BnfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bnf
