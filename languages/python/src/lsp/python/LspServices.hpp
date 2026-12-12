// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "python/CoreServices.hpp"

namespace python {

struct PythonSharedServices : PythonSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PythonServices final
    : cursiv::LspServicesFor<PythonCoreServices, PythonSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace python
