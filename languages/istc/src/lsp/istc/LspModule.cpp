#include "istc/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "istc/CoreServices.hpp"

namespace istc {

void install_lsp_module(IstcServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<IstcServices,
                                IstcSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace istc
