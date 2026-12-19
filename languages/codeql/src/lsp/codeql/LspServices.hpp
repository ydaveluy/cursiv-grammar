// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "codeql/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace codeql {

struct CodeqlSharedServices : CodeqlSharedCoreServices,
                              cursiv::SharedLspServices {};

struct CodeqlServices final
    : cursiv::LspServicesFor<CodeqlCoreServices, CodeqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace codeql
