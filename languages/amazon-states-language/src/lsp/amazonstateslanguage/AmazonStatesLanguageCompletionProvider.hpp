#pragma once

#include "cursiv/completion/DefaultCompletionProvider.hpp"
#include "cursiv/utils/JsonValue.hpp"

namespace amazonstateslanguage {

// State names are offered as JSON strings, over the whole string being typed.
class AmazonStatesLanguageCompletionProvider final
    : public cursiv::DefaultCompletionProvider {
 public:
  using DefaultCompletionProvider::DefaultCompletionProvider;

 protected:
  void completionForCrossReference(
      const cursiv::CompletionContext& context, const cursiv::NextFeature& next,
      const cursiv::ReferenceInfo& reference,
      cursiv::CompletionAcceptor accept) const override {
    // The names are matched without the opening quote.
    auto unquoted = context;
    if (unquoted.identifier.starts_with('"'))
      unquoted.identifier.remove_prefix(1);
    unquoted.insertRange = context.replaceRange;
    DefaultCompletionProvider::completionForCrossReference(unquoted, next,
                                                           reference, accept);
  }

  [[nodiscard]] cursiv::CompletionValueItem createReferenceCompletionItem(
      const cursiv::AstNodeDescription& candidate,
      const cursiv::ReferenceInfo& reference,
      const cursiv::CompletionContext& context) const override {
    auto item = DefaultCompletionProvider::createReferenceCompletionItem(
        candidate, reference, context);
    item.insertText = cursiv::JsonValue(candidate.name).toJsonString();
    item.filterText = item.insertText;
    return item;
  }
};

}  // namespace amazonstateslanguage
