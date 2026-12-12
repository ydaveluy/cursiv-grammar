#include "arithmetic/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "arithmetic/CoreServices.hpp"

namespace arithmetic {

void install_lsp_module(ArithmeticServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ArithmeticServices,
                                ArithmeticSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace arithmetic
