#include "gtin/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "gtin/CoreServices.hpp"

namespace gtin {

void install_lsp_module(GtinServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GtinServices,
                                GtinSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace gtin
