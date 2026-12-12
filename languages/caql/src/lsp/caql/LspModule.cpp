#include "caql/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "caql/CoreServices.hpp"

namespace caql {

void install_lsp_module(CaqlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CaqlServices,
                                CaqlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace caql
