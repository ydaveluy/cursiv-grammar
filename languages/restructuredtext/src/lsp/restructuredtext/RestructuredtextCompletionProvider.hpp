#pragma once

#include <cctype>
#include <string>
#include <string_view>

#include "cursiv/completion/DefaultCompletionProvider.hpp"
#include "cursiv/syntax-tree/CstUtils.hpp"

namespace restructuredtext {

// A target is inserted as a whole reference, unless a name follows already.
// An open backtick is part of what is replaced. An alias takes the name bare.
class RestructuredtextCompletionProvider final
    : public cursiv::DefaultCompletionProvider {
 public:
  using DefaultCompletionProvider::DefaultCompletionProvider;

 protected:
  [[nodiscard]] cursiv::CompletionValueItem createReferenceCompletionItem(
      const cursiv::AstNodeDescription& candidate,
      const cursiv::ReferenceInfo& reference,
      const cursiv::CompletionContext& context) const override {
    auto item = DefaultCompletionProvider::createReferenceCompletionItem(
        candidate, reference, context);
    const auto text = context.textDocument.getText();
    const auto after = context.offset;
    if (after >= text.size() ||
        std::string_view(" \t\r\n.,;:!?)").find(text[after]) !=
            std::string_view::npos) {
      item.insertText = referenceTo(candidate.name);
      item.filterText = candidate.name;
      if (const auto alias = aliasStart(context);
          alias != std::string_view::npos) {
        item.textEdit = cursiv::TextEdit{
            {context.textDocument.positionAt(alias), context.position},
            std::string(candidate.name) + "_"};
      } else if (const auto open = openBacktick(context);
                 open != std::string_view::npos) {
        item.textEdit = cursiv::TextEdit{
            {context.textDocument.positionAt(open), context.position},
            "`" + std::string(candidate.name) + "`_"};
        item.filterText = "`" + std::string(candidate.name);
      }
    }
    return item;
  }

 private:
  // Where the name of `text <name_>` begins on the caret's line, or `npos`: a
  // blank or the backtick stands before its `<`.
  static std::size_t aliasStart(const cursiv::CompletionContext& context) {
    const auto text = context.textDocument.getText();
    const auto open = text.substr(0, context.offset).find_last_of("`<\n");
    if (open == text.npos || open == 0 || text[open] != '<' ||
        std::string_view(" \n`").find(text[open - 1]) == std::string_view::npos)
      return std::string_view::npos;
    return open + 1;
  }

  // The backtick on the caret's line that opens what is typed, or `npos`: the
  // last one, when it is a token of its own and follows no word.
  static std::size_t openBacktick(const cursiv::CompletionContext& context) {
    const auto text = context.textDocument.getText();
    const auto open = text.substr(0, context.offset).find_last_of("`\n");
    if (open == text.npos || text[open] != '`') return text.npos;
    if (open != 0 &&
        (text[open - 1] == '`' ||
         std::isalnum(static_cast<unsigned char>(text[open - 1])) != 0))
      return text.npos;
    const auto token =
        cursiv::findLeafAtOffset(context.document.parseResult.cst(), open);
    return token.end - token.begin == 1 ? open : text.npos;
  }

  // `name_`, in backticks unless the name is a plain word.
  static std::string referenceTo(std::string_view name) {
    bool separated = true;
    bool plain = true;
    for (const unsigned char c : name) {
      const bool separator =
          std::string_view("-._+:").find(c) != std::string_view::npos;
      plain = plain && (separator ? !separated : std::isalnum(c) != 0);
      separated = separator;
    }
    if (plain && !separated) return std::string(name) + "_";
    return "`" + std::string(name) + "`_";
  }
};

}  // namespace restructuredtext
