// The services of the terraform language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "terraform/validation/TerraformValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace terraform {

struct TerraformSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct TerraformCoreServices
    : cursiv::CoreServicesFor<TerraformSharedCoreServices> {
  std::unique_ptr<const TerraformValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(TerraformCoreServices& services);

}  // namespace terraform
