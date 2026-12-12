#include "bcpl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bcpl/CoreServices.hpp"

namespace bcpl {

void install_lsp_module(BcplServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BcplServices,
                                BcplSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bcpl
