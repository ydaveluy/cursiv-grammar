#include "powerbuilderdw/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "powerbuilderdw/CoreServices.hpp"

namespace powerbuilderdw {

void install_lsp_module(PowerbuilderdwServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PowerbuilderdwServices,
                                PowerbuilderdwSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace powerbuilderdw
