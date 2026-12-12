#include "arden/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "arden/CoreServices.hpp"

namespace arden {

void install_lsp_module(ArdenServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ArdenServices,
                                ArdenSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace arden
