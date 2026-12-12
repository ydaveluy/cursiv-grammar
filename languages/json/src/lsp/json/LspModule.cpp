#include "json/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "json/CoreServices.hpp"

namespace json {

void install_lsp_module(JsonServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<JsonServices,
                                JsonSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace json
