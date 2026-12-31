#include "antlr/references/AntlrScopeProvider.hpp"

#include <algorithm>
#include <ranges>
#include <string>
#include <string_view>

#include "antlr/workspace/AntlrWorkspaceManager.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/syntax-tree/AstWalk.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace antlr {
namespace {

using Visitor = cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>;

std::string_view folder(const cursiv::Document& document) {
  return std::string_view(document.uri).substr(0, document.uri.rfind('/') + 1);
}

// Whether the reference is an element of a lexer rule.
bool inLexerRule(const cursiv::ReferenceInfo& reference) {
  return cursiv::ast_cast<ast::Element>(reference.container) &&
         cursiv::containerOfType<ast::LexerRule>(reference.container);
}

// Visits what `grammar` declares under that name, or all of it.
bool visitNames(const cursiv::AstNode& grammar, const cursiv::NameQuery& query,
                Visitor visitor) {
  const auto& symbols = grammar.getDocument()->localSymbols;
  return query.name.empty()
             ? std::ranges::all_of(symbols.forContainer(&grammar), visitor)
             : symbols.visitNamed(&grammar, query, visitor);
}

}  // namespace

bool AntlrScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  // `import` and `tokenVocab` name a grammar by its file, in the same folder.
  if (cursiv::ast_cast<ast::Grammar>(target.node)) {
    const auto& document = *target.node->getDocument();
    return folder(document) == folder(*reference.getDocument()) &&
           cursiv::uriFileName(document.uri) ==
               std::string(target.name) + ".g4";
  }
  // A lexer rule only calls lexer rules. Elsewhere, a fragment is no token.
  const auto* const rule = cursiv::ast_cast<ast::LexerRule>(target.node);
  if (inLexerRule(reference)) return rule != nullptr;
  if (rule) return !rule->fragment;
  // An entry of `tokens {}` gives way to the rule that makes the token.
  return !cursiv::ast_cast<ast::Token>(target.node) ||
         visitNames(*target.node->parent, {target.name, true},
                    [](const auto& entry) {
                      const auto* const other =
                          cursiv::ast_cast<ast::LexerRule>(entry.node);
                      return !other || other->fragment;
                    });
}

bool AntlrScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    Visitor visitor) const {
  if (reference.filter().accepts(&cursiv::kAstTypeTag<ast::Grammar>))
    return DefaultScopeProvider::visitGlobalScope(reference, query, visitor);

  // The first grammar holds the reference: its names are local.
  const auto grammars = reach(reference).grammars;
  for (const auto* const grammar : grammars | std::views::drop(1))
    if (!visitNames(*grammar, query, visitor)) return false;
  const auto library = shared.documents->getDocument(kLibraryUri);
  return !library || visitNames(*library->parseResult.value, query, visitor);
}

AntlrScopeProvider::Reach AntlrScopeProvider::reach(
    const cursiv::ReferenceInfo& reference) const {
  Reach reach;
  if (const auto* const grammar =
          reference.getDocument()->parseResult.valueAs<ast::Grammar>())
    follow(reference, *grammar,
           reference.filter().accepts(&cursiv::kAstTypeTag<ast::Token>) &&
               !inLexerRule(reference),
           reach);
  return reach;
}

void AntlrScopeProvider::follow(const cursiv::ReferenceInfo& reference,
                                const ast::Grammar& grammar, bool token,
                                Reach& reach) const {
  reach.grammars.push_back(&grammar);
  const auto add = [&](std::string_view name, bool vocab) {
    const ast::Grammar* next = nullptr;
    if (!name.empty())
      (void)DefaultScopeProvider::visitGlobalScope(
          reference, {name, true}, [&](const auto& entry) {
            const auto* const named =
                cursiv::ast_cast<ast::Grammar>(entry.node);
            if (named && isVisible(reference, entry)) next = named;
            return !next;
          });
    if (!next)
      reach.complete = false;
    else if (std::ranges::find(reach.grammars, next) == reach.grammars.end())
      follow(reference, *next, vocab, reach);
  };
  if (token)
    for (const auto* const option : grammar.options)
      if (option->name == "tokenVocab") add(option->vocab.refText, true);
  for (const auto* const imported : grammar.imports)
    add(imported->grammar.refText, false);
}

}  // namespace antlr
