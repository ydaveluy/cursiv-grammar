#include "graphql/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "graphql/CoreServices.hpp"

namespace graphql {

void install_lsp_module(GraphqlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GraphqlServices,
                                GraphqlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace graphql
