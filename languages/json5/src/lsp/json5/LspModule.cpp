#include "json5/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "json5/CoreServices.hpp"

namespace json5 {

void install_lsp_module(Json5Services& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<Json5Services,
                                Json5SharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace json5
