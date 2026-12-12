#pragma once

#include "cursiv/services/SharedCoreServices.hpp"
#include "protobuf/LspServices.hpp"

namespace protobuf {

// Installs your own editor services, such as a formatter or a hover
// provider, over the defaults. Add yours in LspModule.cpp.
void install_lsp_module(ProtobufServices& services);

// Adds this language to the workspace of the language server; `main` passes
// it to the server.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices);

}  // namespace protobuf
