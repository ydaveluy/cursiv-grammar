#include "redis/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "redis/CoreServices.hpp"

namespace redis {

void install_lsp_module(RedisServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RedisServices,
                                RedisSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace redis
