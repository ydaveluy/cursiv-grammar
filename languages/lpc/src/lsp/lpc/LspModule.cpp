#include "lpc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lpc/CoreServices.hpp"

namespace lpc {

void install_lsp_module(LpcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LpcServices,
                                LpcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lpc
