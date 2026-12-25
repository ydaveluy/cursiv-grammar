// The services of the mdx language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "mdx/validation/MdxValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace mdx {

struct MdxSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct MdxCoreServices : cursiv::CoreServicesFor<MdxSharedCoreServices> {
  std::unique_ptr<const MdxValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(MdxCoreServices& services);

}  // namespace mdx
