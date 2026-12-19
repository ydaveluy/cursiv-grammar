// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cpp/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace cpp {

struct CppSharedServices : CppSharedCoreServices, cursiv::SharedLspServices {};

struct CppServices final
    : cursiv::LspServicesFor<CppCoreServices, CppSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cpp
