#include "modula2pim4/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "modula2pim4/CoreServices.hpp"

namespace modula2pim4 {

void install_lsp_module(Modula2pim4Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Modula2pim4Services,
                                Modula2pim4SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace modula2pim4
