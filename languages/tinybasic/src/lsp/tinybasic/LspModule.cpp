#include "tinybasic/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tinybasic/CoreServices.hpp"

namespace tinybasic {

void install_lsp_module(TinybasicServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TinybasicServices,
                                TinybasicSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tinybasic
