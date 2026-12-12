#include "ron/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ron/CoreServices.hpp"

namespace ron {

void install_lsp_module(RonServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RonServices,
                                RonSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ron
