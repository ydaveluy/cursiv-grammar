// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "bison/CoreServices.hpp"
#include "cursiv/content/DefaultTextDocumentContentProvider.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace bison {

struct BisonSharedServices : BisonSharedCoreServices,
                             cursiv::SharedLspServices {
  // Lets the editor open the document of the predefined tokens.
  BisonSharedServices() {
    textDocumentContentProvider =
        std::make_unique<cursiv::DefaultTextDocumentContentProvider>(
            *this, std::vector<std::string>{"builtin"});
  }
};

struct BisonServices final
    : cursiv::LspServicesFor<BisonCoreServices, BisonSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bison
