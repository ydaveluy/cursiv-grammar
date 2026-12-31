#pragma once

#include <string>

#include "cursiv/completion/DefaultCompletionProvider.hpp"
#include "cursiv/references/NameProvider.hpp"

namespace graphstreamdgs {

// A name is offered as it was added, with its quotes if it has them.
class GraphstreamDgsCompletionProvider final
    : public cursiv::DefaultCompletionProvider {
 public:
  using DefaultCompletionProvider::DefaultCompletionProvider;

 protected:
  void visitReferenceCandidates(
      const cursiv::ReferenceInfo& reference,
      const cursiv::CompletionContext& context,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override {
    DefaultCompletionProvider::visitReferenceCandidates(
        reference, context, [&](const cursiv::AstNodeDescription& candidate) {
          auto written = candidate;
          written.name =
              services.nameProvider->getNameNode(*candidate.node).text();
          return visitor(written);
        });
  }

  // After an opening quote, the whole quoted name is replaced.
  [[nodiscard]] cursiv::CompletionValueItem createReferenceCompletionItem(
      const cursiv::AstNodeDescription& candidate,
      const cursiv::ReferenceInfo& reference,
      const cursiv::CompletionContext& context) const override {
    auto item = DefaultCompletionProvider::createReferenceCompletionItem(
        candidate, reference, context);
    if (context.identifier.starts_with('"') ||
        context.identifier.starts_with('\''))
      item.textEdit =
          cursiv::TextEdit{context.replaceRange, std::string(candidate.name)};
    return item;
  }
};

}  // namespace graphstreamdgs
