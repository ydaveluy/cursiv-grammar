#include "bison/workspace/BisonWorkspaceManager.hpp"

namespace bison {
namespace {

constexpr std::string_view kLibrary =
    R"bison(// The tokens that Bison 3.8 defines itself.
%%

// Where a rule resumes after a syntax error.
%token error 256;

// The end of the input.
%token YYEOF 0 "end of file";

// What the scanner returns for a text that is no token, then for an error that
// it has already reported.
%token YYUNDEF 257 "invalid token";
%token YYerror 256;
)bison";

}  // namespace

void BisonWorkspaceManager::loadAdditionalDocuments(
    std::span<const cursiv::WorkspaceFolder>,
    cursiv::FunctionRef<void(std::string_view, std::string)> add) {
  add(kLibraryUri, std::string(kLibrary));
}

}  // namespace bison
