// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "cursiv/content/DefaultTextDocumentContentProvider.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "refal/CoreServices.hpp"

namespace refal {

struct RefalSharedServices : RefalSharedCoreServices,
                             cursiv::SharedLspServices {
  // Lets the editor open the document of the built-in functions.
  RefalSharedServices() {
    textDocumentContentProvider =
        std::make_unique<cursiv::DefaultTextDocumentContentProvider>(
            *this, std::vector<std::string>{"builtin"});
  }
};

struct RefalServices final
    : cursiv::LspServicesFor<RefalCoreServices, RefalSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace refal
