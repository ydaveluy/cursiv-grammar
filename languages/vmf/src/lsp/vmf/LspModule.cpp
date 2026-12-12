#include "vmf/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "vmf/CoreServices.hpp"

namespace vmf {

void install_lsp_module(VmfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<VmfServices,
                                VmfSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace vmf
