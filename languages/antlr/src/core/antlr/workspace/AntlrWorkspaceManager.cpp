#include "antlr/workspace/AntlrWorkspaceManager.hpp"

namespace antlr {
namespace {

constexpr std::string_view kLibrary =
    R"g4(// The names that ANTLR 4.13.2 defines itself.
lexer grammar Library;

// The channel that the parser reads, then one that it does not.
channels { DEFAULT_TOKEN_CHANNEL, HIDDEN }

// The mode in which a lexer starts.
mode DEFAULT_MODE;

// The end of the input.
EOF: ;
)g4";

}  // namespace

void AntlrWorkspaceManager::loadAdditionalDocuments(
    std::span<const cursiv::WorkspaceFolder>,
    cursiv::FunctionRef<void(std::string_view, std::string)> add) {
  add(kLibraryUri, std::string(kLibrary));
}

}  // namespace antlr
