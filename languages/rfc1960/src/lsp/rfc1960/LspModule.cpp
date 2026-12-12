#include "rfc1960/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rfc1960/CoreServices.hpp"

namespace rfc1960 {

void install_lsp_module(Rfc1960Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Rfc1960Services,
                                Rfc1960SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rfc1960
