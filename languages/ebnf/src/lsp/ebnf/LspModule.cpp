#include "ebnf/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ebnf/CoreServices.hpp"

namespace ebnf {

void install_lsp_module(EbnfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<EbnfServices,
                                EbnfSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ebnf
