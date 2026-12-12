#include "telephone/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "telephone/CoreServices.hpp"

namespace telephone {

void install_lsp_module(TelephoneServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TelephoneServices,
                                TelephoneSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace telephone
