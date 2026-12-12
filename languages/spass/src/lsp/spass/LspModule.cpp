#include "spass/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "spass/CoreServices.hpp"

namespace spass {

void install_lsp_module(SpassServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SpassServices,
                                SpassSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace spass
