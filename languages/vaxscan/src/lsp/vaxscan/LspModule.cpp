#include "vaxscan/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "vaxscan/CoreServices.hpp"

namespace vaxscan {

void install_lsp_module(VaxscanServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<VaxscanServices,
                                VaxscanSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace vaxscan
