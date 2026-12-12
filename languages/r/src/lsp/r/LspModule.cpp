#include "r/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "r/CoreServices.hpp"

namespace r {

void install_lsp_module(RServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RServices,
                                RSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace r
