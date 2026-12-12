// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "javadoc/CoreServices.hpp"

namespace javadoc {

struct JavadocSharedServices : JavadocSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JavadocServices final
    : cursiv::LspServicesFor<JavadocCoreServices, JavadocSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace javadoc
