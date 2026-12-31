#pragma once

#include <array>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"

namespace flatbuffers {

namespace ast {
struct Decl;
}

// The files that a schema includes, itself or through another include.
class FlatbuffersIncludes final : public cursiv::DefaultCoreService {
 public:
  explicit FlatbuffersIncludes(const cursiv::CoreServices& services);

  struct Closure {
    std::unordered_set<cursiv::DocumentId> documents;
    std::unordered_set<std::string> uris;  // every include looked up
    bool complete = true;  // false when a file is not in the workspace
    // The tables of the schema itself, by name, in the order of the text.
    std::unordered_map<std::string_view, std::vector<ast::Decl*>> tables;
  };
  // Kept until one of the files looked up changes.
  [[nodiscard]] std::shared_ptr<const Closure> of(
      const cursiv::Document& document) const;

 private:
  void onUpdate(std::span<const std::string_view> changed,
                std::span<const std::string_view> deleted);

  mutable std::mutex _mutex;
  mutable std::unordered_map<cursiv::DocumentId, std::shared_ptr<const Closure>>
      _closures;
  std::array<cursiv::Subscription, 2> _subscriptions;
};

}  // namespace flatbuffers
