#include "argus/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "argus/CoreServices.hpp"

namespace argus {

void install_lsp_module(ArgusServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ArgusServices,
                                ArgusSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace argus
