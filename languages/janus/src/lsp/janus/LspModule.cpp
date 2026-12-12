#include "janus/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "janus/CoreServices.hpp"

namespace janus {

void install_lsp_module(JanusServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<JanusServices,
                                JanusSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace janus
