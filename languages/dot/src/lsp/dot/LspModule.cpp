#include "dot/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "dot/CoreServices.hpp"

namespace dot {

void install_lsp_module(DotServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DotServices,
                                DotSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace dot
