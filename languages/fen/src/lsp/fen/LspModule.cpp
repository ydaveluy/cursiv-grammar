#include "fen/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "fen/CoreServices.hpp"

namespace fen {

void install_lsp_module(FenServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<FenServices,
                                FenSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace fen
