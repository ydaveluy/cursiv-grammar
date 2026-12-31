#include "muddb/LspModule.hpp"

#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "muddb/CoreServices.hpp"

namespace muddb {

void install_lsp_module(MuddbServices& services) {
  // No rename: an object number is the place of the object in the dump.
  services.renameProvider = nullptr;
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MuddbServices, MuddbSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace muddb
