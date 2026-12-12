#include "gff3/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "gff3/CoreServices.hpp"

namespace gff3 {

void install_lsp_module(Gff3Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Gff3Services,
                                Gff3SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace gff3
