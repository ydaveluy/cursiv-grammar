#include "chip8/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "chip8/CoreServices.hpp"

namespace chip8 {

void install_lsp_module(Chip8Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Chip8Services,
                                Chip8SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace chip8
