#include "bison/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bison/CoreServices.hpp"

namespace bison {

void install_lsp_module(BisonServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BisonServices,
                                BisonSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bison
