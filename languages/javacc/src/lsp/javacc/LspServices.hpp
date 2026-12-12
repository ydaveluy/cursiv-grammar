// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "javacc/CoreServices.hpp"

namespace javacc {

struct JavaccSharedServices : JavaccSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JavaccServices final
    : cursiv::LspServicesFor<JavaccCoreServices, JavaccSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace javacc
