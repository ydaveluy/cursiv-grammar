// The services of the pddl language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "pddl/validation/PddlValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace pddl {

struct PddlSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct PddlCoreServices : cursiv::CoreServicesFor<PddlSharedCoreServices> {
  std::unique_ptr<const PddlValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(PddlCoreServices& services);

}  // namespace pddl
