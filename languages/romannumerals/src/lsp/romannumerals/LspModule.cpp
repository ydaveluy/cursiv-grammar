#include "romannumerals/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "romannumerals/CoreServices.hpp"

namespace romannumerals {

void install_lsp_module(RomannumeralsServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RomannumeralsServices,
                                RomannumeralsSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace romannumerals
