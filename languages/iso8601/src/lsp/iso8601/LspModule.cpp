#include "iso8601/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "iso8601/CoreServices.hpp"

namespace iso8601 {

void install_lsp_module(Iso8601Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Iso8601Services,
                                Iso8601SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace iso8601
