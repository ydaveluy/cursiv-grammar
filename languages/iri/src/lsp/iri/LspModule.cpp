#include "iri/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "iri/CoreServices.hpp"

namespace iri {

void install_lsp_module(IriServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<IriServices,
                                IriSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace iri
