#include "scala/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "scala/CoreServices.hpp"

namespace scala {

void install_lsp_module(ScalaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ScalaServices,
                                ScalaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace scala
