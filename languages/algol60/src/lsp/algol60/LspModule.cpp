#include "algol60/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "algol60/CoreServices.hpp"

namespace algol60 {

void install_lsp_module(Algol60Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Algol60Services,
                                Algol60SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace algol60
