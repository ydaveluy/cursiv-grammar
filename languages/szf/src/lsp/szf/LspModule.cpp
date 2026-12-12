#include "szf/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "szf/CoreServices.hpp"

namespace szf {

void install_lsp_module(SzfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SzfServices,
                                SzfSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace szf
