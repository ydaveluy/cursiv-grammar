#include "css3/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "css3/CoreServices.hpp"

namespace css3 {

void install_lsp_module(Css3Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Css3Services,
                                Css3SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace css3
