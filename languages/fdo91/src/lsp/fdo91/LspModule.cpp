#include "fdo91/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "fdo91/CoreServices.hpp"

namespace fdo91 {

void install_lsp_module(Fdo91Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Fdo91Services,
                                Fdo91SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace fdo91
