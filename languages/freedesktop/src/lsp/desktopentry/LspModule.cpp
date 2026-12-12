#include "desktopentry/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "desktopentry/CoreServices.hpp"

namespace desktopentry {

void install_lsp_module(DesktopEntryServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DesktopEntryServices,
                                DesktopEntrySharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace desktopentry
