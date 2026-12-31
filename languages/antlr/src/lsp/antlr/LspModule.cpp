#include "antlr/LspModule.hpp"

#include <memory>

#include "antlr/AntlrRenameProvider.hpp"
#include "antlr/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace antlr {

void install_lsp_module(AntlrServices& services) {
  services.renameProvider = std::make_unique<AntlrRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AntlrServices, AntlrSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace antlr
