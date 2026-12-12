#include "elixir/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "elixir/CoreServices.hpp"

namespace elixir {

void install_lsp_module(ElixirServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ElixirServices,
                                ElixirSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace elixir
