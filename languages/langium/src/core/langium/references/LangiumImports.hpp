#pragma once

#include <array>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"

namespace langium {

// The grammar files that a file imports, directly or through other imports.
class LangiumImports final : public cursiv::DefaultCoreService {
 public:
  explicit LangiumImports(const cursiv::CoreServices& services);

  struct Reach {
    std::vector<cursiv::DocumentId> documents;  // sorted
    std::vector<std::string> uris;              // every file asked for
    bool complete = true;  // false when a file is not in the workspace
  };
  // Kept until one of the files asked for changes.
  [[nodiscard]] std::shared_ptr<const Reach> reach(
      const cursiv::Document& document) const;

 private:
  void onUpdate(std::span<const std::string_view> changed,
                std::span<const std::string_view> deleted);

  mutable std::mutex _mutex;
  mutable std::unordered_map<cursiv::DocumentId, std::shared_ptr<const Reach>>
      _reaches;
  std::array<cursiv::Subscription, 2> _subscriptions;
};

}  // namespace langium
