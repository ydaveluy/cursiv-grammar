#include "sici/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "sici/CoreServices.hpp"

namespace sici {

void install_lsp_module(SiciServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SiciServices,
                                SiciSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace sici
