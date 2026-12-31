#pragma once

#include <algorithm>
#include <iterator>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/utils/DocumentCache.hpp"
#include "cursiv/workspace/Document.hpp"
#include "graphstreamdgs/ast.hpp"

namespace graphstreamdgs {

// A file sees its own names only. A name means the last node or edge of that
// name added before the event, unless `dn`, `de` or `cl` has removed it since.
class GraphstreamDgsScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  explicit GraphstreamDgsScopeProvider(const cursiv::CoreServices& services)
      : DefaultScopeProvider(services),
        _histories(shared, cursiv::DocumentState::Linked) {}

  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override {
    const auto& document = *reference.getDocument();
    const bool edge =
        cursiv::ast_cast<ast::ChangeEdge>(reference.container) != nullptr ||
        cursiv::ast_cast<ast::DelEdge>(reference.container) != nullptr;
    const auto use = reference.container->cstNodeId;
    const cursiv::AstNodeDescription* last = nullptr;
    _histories.withValue(
        document.id, [&] { return history(document); },
        [&](const History& all) {
          const auto& names = edge ? all.edges : all.nodes;
          const auto found = names.find(name);
          if (found == names.end()) return;
          const auto& changes = found->second;
          const auto after =
              std::ranges::lower_bound(changes, use, {}, &Change::at);
          if (after == changes.begin()) return;
          const auto& change = *std::prev(after);
          const auto cleared = std::ranges::lower_bound(all.clears, use);
          if (cleared == all.clears.begin() || *std::prev(cleared) < change.at)
            last = change.declaration;
        });
    return last;
  }

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    const auto* const entry = getScopeEntry(reference, target.name);
    return entry != nullptr && entry->symbolId == target.symbolId;
  }
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }

 private:
  // What an event does to a name: it adds `declaration`, or removes the name
  // when that is null.
  struct Change {
    cursiv::NodeId at;
    const cursiv::AstNodeDescription* declaration;
  };
  using Changes = std::unordered_map<std::string_view, std::vector<Change>>;
  // The changes of each name and the places of `cl`, in file order.
  struct History {
    Changes nodes;
    Changes edges;
    std::vector<cursiv::NodeId> clears;
  };

  static History history(const cursiv::Document& document) {
    History all;
    for (const auto& entry :
         document.localSymbols.forContainer(document.parseResult.value)) {
      auto& names =
          cursiv::ast_cast<ast::AddEdge>(entry.node) ? all.edges : all.nodes;
      names[entry.name].push_back({entry.symbolId, &entry});
    }
    for (const auto* const event :
         cursiv::ast_cast<ast::Document>(document.parseResult.value)->events) {
      const auto at = event->cstNodeId;
      if (const auto* const node = cursiv::ast_cast<ast::DelNode>(event))
        all.nodes[node->id.refText].push_back({at, nullptr});
      else if (const auto* const edge = cursiv::ast_cast<ast::DelEdge>(event))
        all.edges[edge->id.refText].push_back({at, nullptr});
      else if (cursiv::ast_cast<ast::Clear>(event))
        all.clears.push_back(at);
    }
    for (auto* const names : {&all.nodes, &all.edges})
      for (auto& [name, changes] : *names)
        std::ranges::sort(changes, {}, &Change::at);
    return all;
  }

  cursiv::DocumentCache<History> _histories;
};

}  // namespace graphstreamdgs
