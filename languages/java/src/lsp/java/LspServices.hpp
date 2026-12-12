// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "java/CoreServices.hpp"

namespace java {

struct JavaSharedServices : JavaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JavaServices final
    : cursiv::LspServicesFor<JavaCoreServices, JavaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace java
