#include "hypertalk/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "hypertalk/CoreServices.hpp"

namespace hypertalk {

void install_lsp_module(HypertalkServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<HypertalkServices,
                                HypertalkSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace hypertalk
