#include "edn/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "edn/CoreServices.hpp"

namespace edn {

void install_lsp_module(EdnServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<EdnServices,
                                EdnSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace edn
