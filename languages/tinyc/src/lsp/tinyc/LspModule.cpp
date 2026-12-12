#include "tinyc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tinyc/CoreServices.hpp"

namespace tinyc {

void install_lsp_module(TinycServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TinycServices,
                                TinycSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tinyc
