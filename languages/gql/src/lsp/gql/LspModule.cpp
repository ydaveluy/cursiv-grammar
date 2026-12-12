#include "gql/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "gql/CoreServices.hpp"

namespace gql {

void install_lsp_module(GqlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GqlServices,
                                GqlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace gql
