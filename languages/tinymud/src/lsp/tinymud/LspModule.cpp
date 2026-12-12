#include "tinymud/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tinymud/CoreServices.hpp"

namespace tinymud {

void install_lsp_module(TinymudServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TinymudServices,
                                TinymudSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tinymud
