// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "c/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace c {

struct CSharedServices : CSharedCoreServices, cursiv::SharedLspServices {};

struct CServices final
    : cursiv::LspServicesFor<CCoreServices, CSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace c
