#include "limbo/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "limbo/CoreServices.hpp"

namespace limbo {

void install_lsp_module(LimboServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LimboServices,
                                LimboSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace limbo
