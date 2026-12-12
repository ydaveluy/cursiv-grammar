#include "sdl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "sdl/CoreServices.hpp"

namespace sdl {

void install_lsp_module(SdlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SdlServices,
                                SdlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace sdl
