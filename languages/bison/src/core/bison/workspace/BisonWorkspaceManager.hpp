#pragma once

#include <span>
#include <string>
#include <string_view>

#include "cursiv/utils/FunctionRef.hpp"
#include "cursiv/workspace/DefaultWorkspaceManager.hpp"

namespace bison {

// The document that declares Bison's predefined tokens.
inline constexpr std::string_view kLibraryUri = "builtin:/library.y";

class BisonWorkspaceManager final : public cursiv::DefaultWorkspaceManager {
 public:
  using DefaultWorkspaceManager::DefaultWorkspaceManager;

 protected:
  void loadAdditionalDocuments(
      std::span<const cursiv::WorkspaceFolder>,
      cursiv::FunctionRef<void(std::string_view, std::string)> add) override;
};

}  // namespace bison
