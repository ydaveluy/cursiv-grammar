#include "rexx/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rexx/CoreServices.hpp"

namespace rexx {

void install_lsp_module(RexxServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RexxServices,
                                RexxSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rexx
