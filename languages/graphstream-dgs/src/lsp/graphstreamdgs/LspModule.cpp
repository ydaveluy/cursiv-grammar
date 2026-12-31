#include "graphstreamdgs/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "graphstreamdgs/CoreServices.hpp"
#include "graphstreamdgs/GraphstreamDgsCompletionProvider.hpp"

namespace graphstreamdgs {

void install_lsp_module(GraphstreamDgsServices& services) {
  services.completionProvider =
      std::make_unique<GraphstreamDgsCompletionProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GraphstreamDgsServices,
                              GraphstreamDgsSharedServices, install_core_module,
                              install_lsp_module>(sharedServices);
}

}  // namespace graphstreamdgs
