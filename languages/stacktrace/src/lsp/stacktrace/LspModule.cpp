#include "stacktrace/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "stacktrace/CoreServices.hpp"

namespace stacktrace {

void install_lsp_module(StacktraceServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<StacktraceServices,
                                StacktraceSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace stacktrace
