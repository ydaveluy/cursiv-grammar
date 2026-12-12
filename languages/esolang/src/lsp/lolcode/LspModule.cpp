#include "lolcode/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lolcode/CoreServices.hpp"

namespace lolcode {

void install_lsp_module(LolcodeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LolcodeServices,
                                LolcodeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lolcode
