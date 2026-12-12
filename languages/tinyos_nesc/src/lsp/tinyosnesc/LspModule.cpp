#include "tinyosnesc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tinyosnesc/CoreServices.hpp"

namespace tinyosnesc {

void install_lsp_module(TinyosNescServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TinyosNescServices,
                                TinyosNescSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tinyosnesc
