#include "sysmlv2/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "sysmlv2/CoreServices.hpp"

namespace sysmlv2 {

void install_lsp_module(SysmlV2Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SysmlV2Services,
                                SysmlV2SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace sysmlv2
