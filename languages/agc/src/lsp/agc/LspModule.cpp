#include "agc/LspModule.hpp"

#include "agc/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace agc {

void install_lsp_module(AgcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AgcServices, AgcSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace agc
