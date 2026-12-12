#include "bnf/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bnf/CoreServices.hpp"

namespace bnf {

void install_lsp_module(BnfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BnfServices,
                                BnfSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bnf
