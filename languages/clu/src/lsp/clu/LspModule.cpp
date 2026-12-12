#include "clu/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "clu/CoreServices.hpp"

namespace clu {

void install_lsp_module(CluServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CluServices,
                                CluSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace clu
