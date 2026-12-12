#include "cql3/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "cql3/CoreServices.hpp"

namespace cql3 {

void install_lsp_module(Cql3Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Cql3Services,
                                Cql3SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace cql3
