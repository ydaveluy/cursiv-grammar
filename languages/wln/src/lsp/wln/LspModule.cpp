#include "wln/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "wln/CoreServices.hpp"

namespace wln {

void install_lsp_module(WlnServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<WlnServices,
                                WlnSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace wln
