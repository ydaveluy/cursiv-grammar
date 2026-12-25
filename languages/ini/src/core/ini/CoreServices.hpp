// The services of the ini language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "ini/IniReader.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace ini {

struct IniSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct IniCoreServices : cursiv::CoreServicesFor<IniSharedCoreServices> {
  std::unique_ptr<const IniReader> reader;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(IniCoreServices& services);

}  // namespace ini
