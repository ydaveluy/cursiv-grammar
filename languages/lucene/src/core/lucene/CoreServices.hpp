// The services of the lucene language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "lucene/validation/LuceneValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace lucene {

struct LuceneSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct LuceneCoreServices : cursiv::CoreServicesFor<LuceneSharedCoreServices> {
  std::unique_ptr<const LuceneValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(LuceneCoreServices& services);

}  // namespace lucene
