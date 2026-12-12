#include "ctl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ctl/CoreServices.hpp"

namespace ctl {

void install_lsp_module(CtlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CtlServices,
                                CtlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ctl
