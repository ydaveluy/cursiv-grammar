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
#include "protobuf/ast.hpp"

namespace protobuf {

class ProtobufImports final : public cursiv::DefaultCoreService {
 public:
  explicit ProtobufImports(const cursiv::CoreServices& services);

  // Direct imports and their public re-exports, in lookup order.
  [[nodiscard]] std::vector<std::shared_ptr<const cursiv::Document>> load(
      const cursiv::Document& document, const ast::Document& root,
      const cursiv::CancellationToken& token) const;

 private:
  void onUpdate(std::span<const std::string_view> changed,
                std::span<const std::string_view> deleted);
  void onReset(const cursiv::Document& document, cursiv::DocumentState state);

  mutable std::mutex _mutex;
  mutable std::unordered_map<cursiv::DocumentId, std::vector<std::string>>
      _candidates;
  std::array<cursiv::Subscription, 2> _subscriptions;
};

}  // namespace protobuf
