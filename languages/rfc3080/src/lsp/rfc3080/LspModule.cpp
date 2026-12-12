#include "rfc3080/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rfc3080/CoreServices.hpp"

namespace rfc3080 {

void install_lsp_module(Rfc3080Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Rfc3080Services,
                                Rfc3080SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rfc3080
