#include "rfc822/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rfc822/CoreServices.hpp"

namespace rfc822 {

void install_lsp_module(Rfc822Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Rfc822Services,
                                Rfc822SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rfc822
