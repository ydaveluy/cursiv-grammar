#include "xyz/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "xyz/CoreServices.hpp"

namespace xyz {

void install_lsp_module(XyzServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<XyzServices,
                                XyzSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace xyz
