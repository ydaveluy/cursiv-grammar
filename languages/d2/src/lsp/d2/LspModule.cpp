#include "d2/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "d2/CoreServices.hpp"

namespace d2 {

void install_lsp_module(D2Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<D2Services,
                                D2SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace d2
