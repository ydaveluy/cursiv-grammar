#include "langium/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "langium/CoreServices.hpp"

namespace langium {

void install_lsp_module(LangiumServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LangiumServices,
                                LangiumSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace langium
