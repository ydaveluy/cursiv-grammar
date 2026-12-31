#pragma once

#include <span>
#include <string>
#include <string_view>

#include "cursiv/utils/FunctionRef.hpp"
#include "cursiv/workspace/DefaultWorkspaceManager.hpp"

namespace pest {

// The document that declares pest's built-in rules.
inline constexpr std::string_view kLibraryUri = "builtin:/library.pest";

class PestWorkspaceManager final : public cursiv::DefaultWorkspaceManager {
 public:
  using DefaultWorkspaceManager::DefaultWorkspaceManager;

 protected:
  void loadAdditionalDocuments(
      std::span<const cursiv::WorkspaceFolder>,
      cursiv::FunctionRef<void(std::string_view, std::string)> add) override;
};

}  // namespace pest
