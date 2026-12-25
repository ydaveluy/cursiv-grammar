// The services of the kuka language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "kuka/validation/KukaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace kuka {

struct KukaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct KukaCoreServices : cursiv::CoreServicesFor<KukaSharedCoreServices> {
  std::unique_ptr<const KukaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(KukaCoreServices& services);

}  // namespace kuka
