#include "v/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "v/CoreServices.hpp"

namespace v {

void install_lsp_module(VServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<VServices,
                                VSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace v
