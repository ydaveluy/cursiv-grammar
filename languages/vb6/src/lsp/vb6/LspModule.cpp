#include "vb6/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "vb6/CoreServices.hpp"

namespace vb6 {

void install_lsp_module(Vb6Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Vb6Services,
                                Vb6SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace vb6
