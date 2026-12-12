#include "dcm/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "dcm/CoreServices.hpp"

namespace dcm {

void install_lsp_module(DcmServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DcmServices,
                                DcmSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace dcm
