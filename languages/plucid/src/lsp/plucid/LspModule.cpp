#include "plucid/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "plucid/CoreServices.hpp"

namespace plucid {

void install_lsp_module(PlucidServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PlucidServices,
                                PlucidSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace plucid
