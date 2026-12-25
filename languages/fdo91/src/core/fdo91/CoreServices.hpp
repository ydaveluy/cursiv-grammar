// The services of the fdo91 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "fdo91/validation/Fdo91Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace fdo91 {

struct Fdo91SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Fdo91CoreServices : cursiv::CoreServicesFor<Fdo91SharedCoreServices> {
  std::unique_ptr<const Fdo91Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Fdo91CoreServices& services);

}  // namespace fdo91
