#include "ada/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ada/CoreServices.hpp"

namespace ada {

void install_lsp_module(AdaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AdaServices,
                                AdaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ada
