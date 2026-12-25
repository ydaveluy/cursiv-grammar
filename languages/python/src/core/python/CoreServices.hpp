// The services of the python language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "python/validation/PythonValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace python {

struct PythonSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PythonCoreServices : cursiv::CoreServicesFor<PythonSharedCoreServices> {
  std::unique_ptr<const PythonValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PythonCoreServices& services);

}  // namespace python
