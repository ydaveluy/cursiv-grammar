// The services of the clojure language.
#pragma once

#include <memory>

#include "clojure/validation/ClojureValidator.hpp"
#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace clojure {

struct ClojureSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct ClojureCoreServices
    : cursiv::CoreServicesFor<ClojureSharedCoreServices> {
  std::unique_ptr<const ClojureValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(ClojureCoreServices& services);

}  // namespace clojure
