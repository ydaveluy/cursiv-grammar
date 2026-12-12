// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "clojure/CoreServices.hpp"

namespace clojure {

struct ClojureSharedServices : ClojureSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ClojureServices final
    : cursiv::LspServicesFor<ClojureCoreServices, ClojureSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace clojure
