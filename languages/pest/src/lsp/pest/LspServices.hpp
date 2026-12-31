// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cursiv/content/DefaultTextDocumentContentProvider.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pest/CoreServices.hpp"

namespace pest {

struct PestSharedServices : PestSharedCoreServices, cursiv::SharedLspServices {
  // Lets the editor open the document of the built-in rules.
  PestSharedServices() {
    textDocumentContentProvider =
        std::make_unique<cursiv::DefaultTextDocumentContentProvider>(
            *this, std::vector<std::string>{"builtin"});
  }
};

struct PestServices final
    : cursiv::LspServicesFor<PestCoreServices, PestSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pest
