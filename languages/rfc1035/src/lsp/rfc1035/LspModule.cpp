#include "rfc1035/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rfc1035/CoreServices.hpp"

namespace rfc1035 {

void install_lsp_module(Rfc1035Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Rfc1035Services,
                                Rfc1035SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rfc1035
