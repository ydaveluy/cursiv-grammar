#include "lark/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lark/CoreServices.hpp"

namespace lark {

void install_lsp_module(LarkServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LarkServices,
                                LarkSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lark
