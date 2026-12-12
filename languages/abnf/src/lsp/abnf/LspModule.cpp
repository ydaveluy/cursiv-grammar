#include "abnf/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "abnf/CoreServices.hpp"

namespace abnf {

void install_lsp_module(AbnfServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AbnfServices,
                                AbnfSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace abnf
