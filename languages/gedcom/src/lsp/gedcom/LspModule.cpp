#include "gedcom/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "gedcom/CoreServices.hpp"

namespace gedcom {

void install_lsp_module(GedcomServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GedcomServices,
                                GedcomSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace gedcom
