// The services of the cpp language.
#pragma once

#include <memory>

#include "cpp/validation/CppValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace cpp {

struct CppSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct CppCoreServices : cursiv::CoreServicesFor<CppSharedCoreServices> {
  std::unique_ptr<const CppValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(CppCoreServices& services);

}  // namespace cpp
