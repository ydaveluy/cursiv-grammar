#include "cto/LspModule.hpp"

#include "cto/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace cto {

void install_lsp_module(CtoServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CtoServices, CtoSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cto
