#include "cobol85/LspModule.hpp"

#include "cobol85/CoreServices.hpp"
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace cobol85 {

void install_lsp_module(Cobol85Services& services) {
  // No rename: the statements name data items as plain text.
  services.renameProvider = nullptr;
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Cobol85Services, Cobol85SharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cobol85
