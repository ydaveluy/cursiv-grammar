#include "dice/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "dice/CoreServices.hpp"

namespace dice {

void install_lsp_module(DiceServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DiceServices,
                                DiceSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace dice
