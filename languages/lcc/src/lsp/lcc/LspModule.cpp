#include "lcc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lcc/CoreServices.hpp"

namespace lcc {

void install_lsp_module(LccServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LccServices,
                                LccSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lcc
