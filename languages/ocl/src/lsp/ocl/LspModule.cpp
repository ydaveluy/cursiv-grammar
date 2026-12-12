#include "ocl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ocl/CoreServices.hpp"

namespace ocl {

void install_lsp_module(OclServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<OclServices,
                                OclSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ocl
