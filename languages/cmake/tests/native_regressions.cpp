#include <string>
#include <string_view>
#include <vector>

#include "cmake/CoreServices.hpp"
#include "cmake/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"

namespace {
bool collect(const cmake::ast::Argument* argument,
             const cursiv::AstNode* parent,
             std::vector<std::string_view>& out) {
  if (!argument || argument->parent != parent) return false;
  if (const auto* a =
          cursiv::ast_cast<cmake::ast::CompoundArgument>(argument)) {
    out.push_back("(");
    for (const auto* child : a->arguments)
      if (!collect(child, a, out)) return false;
    out.push_back(")");
  } else if (const auto* a =
                 cursiv::ast_cast<cmake::ast::UnquotedArgument>(argument))
    out.push_back(a->text);
  else if (const auto* a =
               cursiv::ast_cast<cmake::ast::QuotedArgument>(argument))
    out.push_back(a->text);
  else if (const auto* a =
               cursiv::ast_cast<cmake::ast::BracketArgument>(argument))
    out.push_back(a->text);
  else
    return false;
  return true;
}
struct Case {
  const char* name;
  const char* text;
  std::vector<std::string_view> arguments;
};
}  // namespace

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<cmake::CmakeCoreServices,
                                               cmake::CmakeSharedCoreServices,
                                               cmake::install_core_module>();
  const std::vector<Case> cases = {
      {"simple",
       "function(probe)\nendfunction()\nprobe(name _name 123 a-b a;b)\n",
       {"name", "_name", "123", "a-b", "a;b"}},
      {"variables",
       R"(probe(${foo_${bar}} "$ENV{HOME}/$CACHE{file}" \${raw [[${raw]]))",
       {"${foo_${bar}}", "$ENV{HOME}/$CACHE{file}", "\\${raw", "${raw"}},
      {"variable-escapes",
       R"(probe("${a\ b}" ${a\!} ${a-b./+1}))",
       {"${a\\ b}", "${a\\!}", "${a-b./+1}"}},
      {"quoted",
       "function(probe)\nendfunction()\nprobe(\"one two\" \"\" \"a\\\"b\" "
       "\"a\\nb\" \"${missing}\" \"$ENV{HOME}\")\n",
       {"one two", "", "a\\\"b", "a\\nb", "${missing}", "$ENV{HOME}"}},
      {"brackets",
       "function(probe)\nendfunction()\nprobe([[plain]] [=[${var}]=] [==[body "
       "]=] inside]==])\n",
       {"plain", "${var}", "body ]=] inside"}},
      {"bracket-leading-lf",
       "function(probe)\nendfunction()\nprobe([[\nfirst\nsecond]])\n",
       {"first\nsecond"}},
      {"bracket-two-lf",
       "function(probe)\nendfunction()\nprobe([=[\n\nbody]=])\n",
       {"\nbody"}},
      {"quoted-continuation",
       "function(probe)\nendfunction()\nprobe(\"a\\\nb\" \"\\\nbody\\\n\")\n",
       {"ab", "body"}},
      {"quoted-literal-lf",
       "function(probe)\nendfunction()\nprobe(\"a\nb\")\n",
       {"a\nb"}},
      {"legacy-quotes",
       "function(probe)\nendfunction()\nprobe(a\"b\"c a\"b c\"d a\"\"b)\n",
       {"a\"b\"c", "a\"b c\"d", "a\"\"b"}},
      {"legacy-makevar",
       "function(probe)\nendfunction()\nprobe($(MAKEVAR) a$(X)b $() $(1_2))\n",
       {"$(MAKEVAR)", "a$(X)b", "$()", "$(1_2)"}},
      {"legacy-bracket-prefix",
       "function(probe)\nendfunction()\nprobe([\"a b\"c [=abc [ [abc "
       "abc[=def)\n",
       {"[\"a b\"c", "[=abc", "[", "[abc", "abc[=def"}},
      {"legacy-escapes",
       "function(probe)\nendfunction()\nprobe(a\\ b a\\(b\\) a\\#b a\\;b)\n",
       {"a\\ b", "a\\(b\\)", "a\\#b", "a\\;b"}},
      {"line-comment-equals",
       "function(probe)\nendfunction()\nprobe(a #[=ordinary\nb)\n",
       {"a", "b"}},
      {"line-comment-equals-many",
       "function(probe)\nendfunction()\nprobe(a #[==] ordinary\nb)\n",
       {"a", "b"}},
      {"line-comment-bracket",
       "function(probe)\nendfunction()\nprobe(a #[ ordinary\nb)\n",
       {"a", "b"}},
      {"line-comment-empty",
       "function(probe)\nendfunction()\nprobe(a #\nb)\n",
       {"a", "b"}},
      {"bracket-comment",
       "function(probe)\nendfunction()\nprobe(a #[=[\nignored\n]=] b)\n",
       {"a", "b"}},
      {"bracket-comment-adjacent",
       "function(probe)\nendfunction()\nprobe(a #[[ignored]] b)\n",
       {"a", "b"}},
      {"parentheses",
       "function(probe)\nendfunction()\nprobe((a b) c (d (e)))\n",
       {"(", "a", "b", ")", "c", "(", "d", "(", "e", ")", ")"}},
      {"unicode",
       "function(probe)\nendfunction()\nprobe(café \"日本語\" [[λ]])\n",
       {"café", "日本語", "λ"}},
      {"quoted-adjacency",
       "function(probe)\nendfunction()\nprobe(\"a\"b c\"d\" \"e\"\"f\")\n",
       {"a", "b", "c\"d\"", "e", "f"}},
      {"unquoted-closing-bracket",
       "function(probe)\nendfunction()\nprobe(x]\"#\" [hi]\"(\")\n",
       {"x]", "#", "[hi]", "("}},
      {"bracket-close-runs",
       "function(probe)\nendfunction()\nprobe([==[a ]===] b ]] c]==])\n",
       {"a ]===] b ]] c"}},
      {"crlf",
       "function(probe)\nendfunction()\nprobe([[\r\na\r\nb]] \"x\r\ny\" "
       "\"a\\\r\nb\")\n",
       {"a\nb", "x\ny", "ab"}},
      {"bracket-before-parentheses",
       "function(probe)\nendfunction()\nprobe([[a]](b))\n",
       {"a", "(", "b", ")"}},
      {"bracket-comment-after-unquoted",
       "function(probe)\nendfunction()\nprobe(a#[[comment]] b)\n",
       {"a", "b"}},
      {"bom", "﻿function(probe)\nendfunction()\nprobe(a)\n", {"a"}},
  };
  for (const auto& c : cases) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, c.text, c.name);
    const auto* file = result.valueAs<cmake::ast::File>();
    REQUIRE(file);
    const cmake::ast::CommandInvocation* probe = nullptr;
    for (const auto* cmd : file->commands)
      if (cmd && cmd->name == "probe") probe = cmd;
    REQUIRE(probe);
    CHECK(probe->parent == file);
    std::vector<std::string_view> args;
    for (const auto* arg : probe->arguments) CHECK(collect(arg, probe, args));
    const auto validation =
        cursiv::test::validationHelper(language.language, c.text);
    CHECK(args == c.arguments);
    CHECK(validation.diagnostics.empty());
  }
  for (const std::string_view text : {" \xEF\xBB\xBF"
                                      "message(ok)",
                                      "# comment\n\xEF\xBB\xBF"
                                      "message(ok)"}) {
    const auto parsed =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  struct Invalid {
    const char* text;
    const char* message;
  };
  for (const auto c : {
           Invalid{"function(probe)\nendfunction()\nprobe([==[not closed]=])\n",
                   "Bracket argument has no matching"},
           Invalid{"function(probe)\nendfunction()\nprobe(a\\qb \"\\1\")\n",
                   "Invalid character escape"},
           Invalid{"set(X ${a${b})\n", "Unclosed variable"},
           Invalid{"set(X \"$ENV{a\")\n", "Unclosed variable"},
           Invalid{"set(X $CACHE{)\n", "Unclosed variable"},
           Invalid{"set(X \"$BAD{x}\")\n", "Invalid variable"},
           Invalid{"set(X ${a!})\n", "Invalid variable"},
           Invalid{"function(probe)\nendfunction()\nprobe\n(a)\n",
                   "Only spaces"},
           Invalid{"function(probe)\nendfunction()\nprobe(a) probe(b)\n",
                   "new line"},
           Invalid{"function(probe)\nendfunction()\nprobe([[a]]b)\n",
                   "Argument not separated"},
           Invalid{"function(probe)\nendfunction()\nprobe([[a]]\"b\")\n",
                   "Argument not separated"},
           Invalid{"function(probe)\nendfunction()\nprobe(\"a\"[[b]])\n",
                   "Argument not separated"},
           Invalid{"function(probe)\nendfunction()\nprobe((a)[[b]])\n",
                   "Argument not separated"},
           Invalid{"function(probe)\nendfunction()\nprobe(#[[comment]]a)\n",
                   "Argument not separated"},
           Invalid{"function(probe)\nendfunction()\nif(TRUE)\nprobe(a)\n",
                   "Missing endif"},
       }) {
    cursiv::test::expectCleanParse(*language.language.parser, c.text, c.text);

    const auto result =
        cursiv::test::validationHelper(language.language, c.text);
    bool found = false;
    for (const auto& diagnostic : result.diagnostics)
      if (diagnostic.message.find(c.message) != std::string::npos) found = true;
    CHECK(found);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("cmake_native_regressions");
}
