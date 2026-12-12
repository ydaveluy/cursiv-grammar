#include "cql/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "cql/CoreServices.hpp"

namespace cql {

void install_lsp_module(CqlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CqlServices,
                                CqlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cql
