#include "wkt/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "wkt/CoreServices.hpp"

namespace wkt {

void install_lsp_module(WktServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<WktServices,
                                WktSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace wkt
