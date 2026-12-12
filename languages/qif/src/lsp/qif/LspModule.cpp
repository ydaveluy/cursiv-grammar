#include "qif/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "qif/CoreServices.hpp"

namespace qif {

void install_lsp_module(QifServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<QifServices,
                                QifSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace qif
