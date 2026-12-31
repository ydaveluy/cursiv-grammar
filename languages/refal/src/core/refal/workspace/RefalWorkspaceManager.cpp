#include "refal/workspace/RefalWorkspaceManager.hpp"

namespace refal {
namespace {

constexpr std::string_view kLibrary =
    R"ref(* The built-in functions of Refal-5, then those Refal-5 lambda adds.
$EXTERN Mu, Add, Arg, Br, Card, Chr, Cp, Dg, Dgall, Div, Divmod, Explode,
        First, Get, Implode, Last, Lenw, Lower, Mod, Mul, Numb, Open, Ord,
        Print, Prout, Put, Putout, Rp, Step, Sub, Symb, Time, Type, Upper,
        Sysfun, Freeze, Freezer, Dn, Up, Ev-met, Residue, GetEnv, System,
        Exit, Close, ExistFile, GetCurrentDirectory, RemoveFile,
        Implode_Ext, Explode_Ext, TimeElapsed, Compare, DeSysfun, XMLParse,
        Random, RandomDigit, Write, ListOfBuiltin, SizeOf, GetPID, GetPPID;
)ref";

}  // namespace

void RefalWorkspaceManager::loadAdditionalDocuments(
    std::span<const cursiv::WorkspaceFolder>,
    cursiv::FunctionRef<void(std::string_view, std::string)> add) {
  add(kLibraryUri, std::string(kLibrary));
}

}  // namespace refal
