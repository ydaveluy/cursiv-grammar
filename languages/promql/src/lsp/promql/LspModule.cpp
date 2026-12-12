#include "promql/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "promql/CoreServices.hpp"

namespace promql {

void install_lsp_module(PromqlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PromqlServices,
                                PromqlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace promql
