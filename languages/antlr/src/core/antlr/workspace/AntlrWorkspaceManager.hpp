#pragma once

#include <span>
#include <string>
#include <string_view>

#include "cursiv/utils/FunctionRef.hpp"
#include "cursiv/workspace/DefaultWorkspaceManager.hpp"

namespace antlr {

// The document that declares the names built into ANTLR.
inline constexpr std::string_view kLibraryUri = "builtin:/library.g4";

class AntlrWorkspaceManager final : public cursiv::DefaultWorkspaceManager {
 public:
  using DefaultWorkspaceManager::DefaultWorkspaceManager;

 protected:
  void loadAdditionalDocuments(
      std::span<const cursiv::WorkspaceFolder>,
      cursiv::FunctionRef<void(std::string_view, std::string)> add) override;
};

}  // namespace antlr
