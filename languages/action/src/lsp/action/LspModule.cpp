#include "action/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "action/CoreServices.hpp"

namespace action {

void install_lsp_module(ActionServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ActionServices,
                                ActionSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace action
