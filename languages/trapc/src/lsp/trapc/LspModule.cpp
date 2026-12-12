#include "trapc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "trapc/CoreServices.hpp"

namespace trapc {

void install_lsp_module(TrapcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TrapcServices,
                                TrapcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace trapc
