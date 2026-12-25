// The services of the fasta language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "fasta/validation/FastaValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace fasta {

struct FastaSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct FastaCoreServices : cursiv::CoreServicesFor<FastaSharedCoreServices> {
  std::unique_ptr<const FastaValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(FastaCoreServices& services);

}  // namespace fasta
