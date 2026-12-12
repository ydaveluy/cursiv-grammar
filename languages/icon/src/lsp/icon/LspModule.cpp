#include "icon/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "icon/CoreServices.hpp"

namespace icon {

void install_lsp_module(IconServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<IconServices,
                                IconSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace icon
