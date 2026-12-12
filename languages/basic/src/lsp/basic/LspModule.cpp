#include "basic/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "basic/CoreServices.hpp"

namespace basic {

void install_lsp_module(BasicServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BasicServices,
                                BasicSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace basic
