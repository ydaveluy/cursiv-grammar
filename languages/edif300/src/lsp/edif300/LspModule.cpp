#include "edif300/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "edif300/CoreServices.hpp"

namespace edif300 {

void install_lsp_module(Edif300Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Edif300Services,
                                Edif300SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace edif300
