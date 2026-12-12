#include "smtlibv2/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "smtlibv2/CoreServices.hpp"

namespace smtlibv2 {

void install_lsp_module(Smtlibv2Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Smtlibv2Services,
                                Smtlibv2SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace smtlibv2
