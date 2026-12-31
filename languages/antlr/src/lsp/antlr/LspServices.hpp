// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "antlr/CoreServices.hpp"
#include "cursiv/content/DefaultTextDocumentContentProvider.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace antlr {

struct AntlrSharedServices : AntlrSharedCoreServices,
                             cursiv::SharedLspServices {
  // Lets the editor open the document of the built-in names.
  AntlrSharedServices() {
    textDocumentContentProvider =
        std::make_unique<cursiv::DefaultTextDocumentContentProvider>(
            *this, std::vector<std::string>{"builtin"});
  }
};

struct AntlrServices final
    : cursiv::LspServicesFor<AntlrCoreServices, AntlrSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace antlr
