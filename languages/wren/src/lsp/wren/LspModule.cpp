#include "wren/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "wren/CoreServices.hpp"

namespace wren {

void install_lsp_module(WrenServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<WrenServices,
                                WrenSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace wren
