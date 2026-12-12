#include "trac/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "trac/CoreServices.hpp"

namespace trac {

void install_lsp_module(TracServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TracServices,
                                TracSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace trac
