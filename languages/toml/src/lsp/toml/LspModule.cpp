#include "toml/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "toml/CoreServices.hpp"

namespace toml {

void install_lsp_module(TomlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TomlServices,
                                TomlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace toml
