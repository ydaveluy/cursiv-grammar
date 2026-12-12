#include "suokif/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "suokif/CoreServices.hpp"

namespace suokif {

void install_lsp_module(SuokifServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SuokifServices,
                                SuokifSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace suokif
