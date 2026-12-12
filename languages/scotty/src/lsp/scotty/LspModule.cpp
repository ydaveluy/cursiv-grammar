#include "scotty/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "scotty/CoreServices.hpp"

namespace scotty {

void install_lsp_module(ScottyServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ScottyServices,
                                ScottySharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace scotty
