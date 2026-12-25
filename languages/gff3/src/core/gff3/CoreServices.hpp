// The services of the gff3 language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "gff3/validation/Gff3Validator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace gff3 {

struct Gff3SharedCoreServices : virtual cursiv::SharedCoreServices {};

struct Gff3CoreServices : cursiv::CoreServicesFor<Gff3SharedCoreServices> {
  std::unique_ptr<const Gff3Validator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(Gff3CoreServices& services);

}  // namespace gff3
