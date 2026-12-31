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
#include "cursiv/utils/FunctionRef.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"
#include "protobuf/ast.hpp"

namespace protobuf {

class ProtobufImports final : public cursiv::DefaultCoreService {
 public:
  explicit ProtobufImports(const cursiv::CoreServices& services);

  // Direct imports and their public re-exports, in lookup order, without the
  // ambiguous ones. A file that is not in the workspace is read from disk.
  [[nodiscard]] std::vector<std::shared_ptr<const cursiv::Document>> load(
      const cursiv::Document& document, const ast::Document& root,
      const cursiv::CancellationToken& token) const;

  // The imports found in the workspace, for references to link to: the nearest
  // file when several match. Kept until one of the URIs tried changes.
  struct Linked {
    std::vector<cursiv::DocumentId> documents;
    std::vector<std::string> tried;  // every URI looked up
    bool complete = true;  // false when an import is missing or ambiguous
  };
  [[nodiscard]] std::shared_ptr<const Linked> linked(
      const cursiv::Document& document) const;

 private:
  using Source = std::shared_ptr<const cursiv::Document>;
  // Looks each import up above the file, then in the workspace folders. `use`
  // takes the nearest file and gives the tree whose public imports follow.
  // False when an import is missing or ambiguous.
  bool visit(
      const cursiv::Document& document, const ast::Document& root,
      cursiv::FunctionRef<Source(const std::string&)> find,
      cursiv::FunctionRef<const ast::Document*(Source, bool ambiguous)> use,
      const cursiv::CancellationToken& token) const;
  void onUpdate(std::span<const std::string_view> changed,
                std::span<const std::string_view> deleted);
  void onReset(const cursiv::Document& document, cursiv::DocumentState state);

  mutable std::mutex _mutex;
  mutable std::unordered_map<cursiv::DocumentId, std::shared_ptr<const Linked>>
      _linked;
  std::array<cursiv::Subscription, 2> _subscriptions;
};

}  // namespace protobuf
