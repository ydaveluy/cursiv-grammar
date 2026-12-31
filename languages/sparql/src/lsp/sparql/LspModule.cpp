#include "sparql/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "sparql/CoreServices.hpp"
#include "sparql/SparqlRenameProvider.hpp"

namespace sparql {

void install_lsp_module(SparqlServices& services) {
  services.renameProvider = std::make_unique<SparqlRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SparqlServices, SparqlSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace sparql
