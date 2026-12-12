#include "flowmatic/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "flowmatic/CoreServices.hpp"

namespace flowmatic {

void install_lsp_module(FlowmaticServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<FlowmaticServices,
                                FlowmaticSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace flowmatic
