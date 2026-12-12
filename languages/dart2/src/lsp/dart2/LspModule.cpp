#include "dart2/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "dart2/CoreServices.hpp"

namespace dart2 {

void install_lsp_module(Dart2Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Dart2Services,
                                Dart2SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace dart2
