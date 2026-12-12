#include "sharc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "sharc/CoreServices.hpp"

namespace sharc {

void install_lsp_module(SharcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SharcServices,
                                SharcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace sharc
