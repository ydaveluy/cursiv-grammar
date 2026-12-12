#include "abb/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "abb/CoreServices.hpp"

namespace abb {

void install_lsp_module(AbbServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AbbServices,
                                AbbSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace abb
