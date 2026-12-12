#include "yini/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "yini/CoreServices.hpp"

namespace yini {

void install_lsp_module(YiniServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<YiniServices,
                                YiniSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace yini
