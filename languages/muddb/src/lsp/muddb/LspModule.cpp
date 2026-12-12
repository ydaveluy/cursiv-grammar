#include "muddb/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "muddb/CoreServices.hpp"

namespace muddb {

void install_lsp_module(MuddbServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MuddbServices,
                                MuddbSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace muddb
