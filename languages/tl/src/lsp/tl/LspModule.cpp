#include "tl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tl/CoreServices.hpp"

namespace tl {

void install_lsp_module(TlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TlServices,
                                TlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tl
