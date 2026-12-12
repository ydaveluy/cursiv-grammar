#include "pl0/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "pl0/CoreServices.hpp"

namespace pl0 {

void install_lsp_module(Pl0Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Pl0Services,
                                Pl0SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace pl0
