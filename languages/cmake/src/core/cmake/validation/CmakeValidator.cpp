#include "cmake/validation/CmakeValidator.hpp"

#include <memory>
#include <string>
#include <vector>

#include "cmake/CoreServices.hpp"
#include "cursiv/grammar/Grammar.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"
#include "cursiv/workspace/Document.hpp"

namespace cmake {
namespace {
std::string lower(std::string_view text) {
  std::string out(text);
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
  return out;
}

bool command_line(std::string_view gap, bool newline) {
  for (std::size_t i = 0; i < gap.size(); ++i) {
    if (gap[i] == '\n') newline = true;
    if (gap[i] != '#') continue;
    std::size_t end = i + 2;
    if (i + 1 < gap.size() && gap[i + 1] == '[')
      while (end < gap.size() && gap[end] == '=') ++end;
    if (i + 1 == gap.size() || gap[i + 1] != '[' || end == gap.size() ||
        gap[end] != '[') {
      const auto line = gap.find('\n', i);
      if (line == gap.npos) break;
      i = line;
      newline = true;
      continue;
    }
    const std::string close = "]" + std::string(end - i - 2, '=') + "]";
    const auto at = gap.find(close, end + 1);
    if (at == gap.npos) break;
    i = at + close.size() - 1;
    newline = false;
  }
  return newline;
}
}  // namespace

void CmakeValidator::checkArgument(const ast::Argument& argument,
                                   cursiv::ValidationAcceptor& accept) const {
  // Bracket arguments and comments require a separator before an adjacent
  // argument.
  if (cursiv::ast_cast<ast::CompoundArgument>(&argument)) return;
  const auto& cst = accept.document().parseResult.cst();
  if (argument.cstNodeId != cursiv::kNoNode) {
    const auto first = cst.subtreeBegin(argument.cstNodeId);
    if (first != 0) {
      const auto previous = cst.leafBefore(first);
      const auto& token = cst[previous];
      if (token.end == cst[first].begin &&
          (token.isHidden() ||
           (cst.grammar() && cst.grammar()->recordRule(token) == "BRACKET") ||
           (cursiv::ast_cast<ast::BracketArgument>(&argument) &&
            cst.text(previous) != "(")))
        accept.error(
            argument,
            "Argument not separated from preceding token by whitespace.",
            "cmake.argument-separation");
    }
  }
  std::string_view text;
  if (const auto* value = cursiv::ast_cast<ast::UnquotedArgument>(&argument)) {
    text = value->text;
    if (text.starts_with('[')) {
      const auto source =
          argument.cstNodeId == cursiv::kNoNode
              ? text
              : cst.text().substr(cst[argument.cstNodeId].begin);
      std::size_t end = 1;
      while (end < source.size() && source[end] == '=') ++end;
      if (end < source.size() && source[end] == '[')
        accept.error(argument,
                     "Bracket argument has no matching closing delimiter.",
                     "cmake.bracket");
    }
  } else if (const auto* value =
                 cursiv::ast_cast<ast::QuotedArgument>(&argument))
    text = value->text;
  else
    return;
  if (text.find('$') == text.npos && text.find('\\') == text.npos) return;
  const auto alnum = [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9');
  };
  const auto nameChar = [&](char c) {
    return alnum(c) || c == '_' || c == '.' || c == '/' || c == '+' || c == '-';
  };
  std::size_t depth = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '\\') {
      if (++i == text.size()) break;
      const char c = text[i];
      if (alnum(c) && c != 't' && c != 'r' && c != 'n')
        accept.error(argument,
                     "Invalid character escape: \\" + std::string(1, c),
                     "cmake.escape");
    } else if (text[i] == '$') {
      const auto begin = i + 1;
      while (i + 1 < text.size() && nameChar(text[i + 1])) ++i;
      if (i + 1 == text.size() || text[i + 1] != '{') continue;
      const auto prefix = text.substr(begin, i + 1 - begin);
      if (!prefix.empty() && prefix != "ENV" && prefix != "CACHE") {
        accept.error(argument, "Invalid variable reference prefix.",
                     "cmake.variable");
        return;
      }
      ++i;
      ++depth;
    } else if (depth && text[i] == '}') {
      --depth;
    } else if (depth && text[i] != '\n' && !nameChar(text[i])) {
      accept.error(argument, "Invalid variable name.", "cmake.variable");
      return;
    }
  }
  if (depth)
    accept.error(argument, "Unclosed variable reference.", "cmake.variable");
}

void CmakeValidator::checkFile(const ast::File& file,
                               cursiv::ValidationAcceptor& accept) const {
  const auto* document = file.getDocument();
  const auto* cst = document ? &document->parseResult.cst() : nullptr;
  std::size_t previous = 0;
  struct Block {
    std::string name;
    const ast::CommandInvocation* command;
    bool seenElse = false;
  };
  std::vector<Block> blocks;
  for (const auto* command : file.commands) {
    if (!command) continue;
    if (cst && command->cstNodeId != cursiv::kNoNode) {
      const auto& span = (*cst)[command->cstNodeId];
      const auto source = cst->text();
      if (span.begin >= previous &&
          !command_line(source.substr(previous, span.begin - previous),
                        previous == 0))
        accept.error(*command, "A command must start on a new line.",
                     "cmake.command-line");
      const auto text = cst->text(command->cstNodeId);
      const auto open = text.find('(');
      if (open != text.npos && open >= command->name.size() &&
          text.substr(command->name.size(), open - command->name.size())
                  .find_first_not_of(" \t\r") != text.npos)
        accept.error(*command,
                     "Only spaces may separate a command name from '('.",
                     "cmake.command-open");
      previous = span.end;
    }
    const auto name = lower(command->name);
    if (name == "if" || name == "while" || name == "foreach" ||
        name == "function" || name == "macro" || name == "block")
      blocks.push_back({name, command});
    else if (name == "else" || name == "elseif") {
      if (blocks.empty() || blocks.back().name != "if" ||
          blocks.back().seenElse)
        accept.error(*command, "Unexpected " + name + "().", "cmake.nesting");
      else if (name == "else")
        blocks.back().seenElse = true;
    } else if (name == "endif" || name == "endwhile" || name == "endforeach" ||
               name == "endfunction" || name == "endmacro" ||
               name == "endblock") {
      if (blocks.empty() || blocks.back().name != name.substr(3))
        accept.error(*command, "Unexpected " + name + "().", "cmake.nesting");
      else
        blocks.pop_back();
    }
  }
  for (const auto& block : blocks)
    accept.error(*block.command, "Missing end" + block.name + "().",
                 "cmake.nesting");
}

void register_validation_checks(CmakeCoreServices& services) {
  using V = CmakeValidator;
  services.validator = std::make_unique<const CmakeValidator>(services);
  services.validationRegistry->registerChecks<&V::checkArgument, &V::checkFile>(
      *services.validator);
}

}  // namespace cmake
