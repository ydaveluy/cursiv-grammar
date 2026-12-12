#include "aql/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "aql/CoreServices.hpp"

namespace aql {

void install_lsp_module(AqlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AqlServices,
                                AqlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace aql
