#include "alef/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "alef/CoreServices.hpp"

namespace alef {

void install_lsp_module(AlefServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AlefServices,
                                AlefSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace alef
