#include "redcode/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "redcode/CoreServices.hpp"

namespace redcode {

void install_lsp_module(RedcodeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RedcodeServices,
                                RedcodeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace redcode
