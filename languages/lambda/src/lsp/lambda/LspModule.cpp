#include "lambda/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lambda/CoreServices.hpp"

namespace lambda {

void install_lsp_module(LambdaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LambdaServices,
                                LambdaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lambda
