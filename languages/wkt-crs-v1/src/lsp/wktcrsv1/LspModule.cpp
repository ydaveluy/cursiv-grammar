#include "wktcrsv1/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "wktcrsv1/CoreServices.hpp"

namespace wktcrsv1 {

void install_lsp_module(WktCrsV1Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<WktCrsV1Services,
                                WktCrsV1SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace wktcrsv1
