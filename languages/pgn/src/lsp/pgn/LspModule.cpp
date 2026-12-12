#include "pgn/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pgn/CoreServices.hpp"

namespace pgn {

void install_lsp_module(PgnServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PgnServices,
                                PgnSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pgn
