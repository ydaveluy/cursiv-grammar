#include "ini/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "ini/CoreServices.hpp"

namespace ini {

void install_lsp_module(IniServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<IniServices, IniSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace ini
