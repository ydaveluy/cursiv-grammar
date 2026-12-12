#include "rego/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rego/CoreServices.hpp"

namespace rego {

void install_lsp_module(RegoServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RegoServices,
                                RegoSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rego
