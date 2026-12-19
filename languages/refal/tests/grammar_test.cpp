// Refal end to end: definitions and external declarations, patterns built
// from symbols/variables/calls, guard conditions, nested blocks, and every
// document in example/ parsing clean.

#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "refal/CoreServices.hpp"
#include "refal/ast.hpp"
#include "refal/generated/Refal/Module.hpp"

namespace {

namespace ast = refal::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      refal::generated::Refal::createParser();
  return *p;
}

bool accepts(std::string_view text) {
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  return r.accepted && !r.cst().recovered();
}

void accepted_texts() {
  CHECK(accepts("Go { = True; }"));
  CHECK(accepts("$ENTRY Go { = True; }"));
  CHECK(accepts("$EXTERNAL Foo;"));
  CHECK(accepts("$EXTERN Foo;"));
  CHECK(accepts("$EXTRN Foo;"));
  CHECK(accepts("$EXTERNAL Foo, Bar, Baz;"));
  // Every variable kind, and a nested call.
  CHECK(accepts("F { s.1 t.2 e.3 = <G e.3>; }"));
  // A guard condition, then a plain result.
  CHECK(accepts("F { s.1, s.1 : 1 = True; }"));
  // The nested-block closing form.
  CHECK(accepts("F { e.1, e.1 : { 1 = True; e.2 = False; } }"));
  // Every symbol spelling.
  CHECK(accepts("F { 42 = True; }"));            // DIGITS
  CHECK(accepts("F { \"a string\" = True; }"));  // STRING
  CHECK(accepts("F { 'a string' = True; }"));    // STRING2
  CHECK(accepts("F { '\\n' = True; }"));         // CHAR
  CHECK(accepts("F { '\\x41' = True; }"));       // CHAR, hex form
  CHECK(accepts("\"QuotedName\" { = True; }"));  // a quoted function name
  // A bare `s`/`t`/`e` is a plain symbol where no `.` follows -- the same
  // letter that opens a variable, read the other way by what follows it.
  CHECK(accepts("F { s = True; }"));
  CHECK(accepts("s { = True; }"));
  // Comments, both forms.
  CHECK(accepts("* a line comment\nF { = True; }"));
  CHECK(accepts("/* a block\n comment */ F { = True; }"));
  // Several definitions, semicolons optional between them.
  CHECK(accepts("F { = True; } G { = False; }"));
  CHECK(accepts("F { = True; }; G { = False; };"));
  // A trailing semicolon inside a block is optional.
  CHECK(accepts("F { s.1 = True;\n     e.1 = False;  }"));
}

void refused_texts() {
  CHECK(!accepts(""));
  CHECK(!accepts("F { }"));        // a block needs at least one sentence
  CHECK(!accepts("F { = True;"));  // unbalanced brace
  CHECK(!accepts("F = True; }"));  // no opening brace
  CHECK(!accepts("F { True }"));   // no '=' and no ':'
  CHECK(!accepts("$EXTERNAL;"));   // a name list needs at least one name
}

std::string load_example(std::string_view name) {
  const std::string path =
      std::string(CURSIV_EXAMPLE_DIR) + "/" + std::string(name);
  return cursiv::test::readFile(path);
}

std::string load_test_doc(std::string_view name) {
  const std::string path =
      std::string(CURSIV_TEST_DIR) + "/" + std::string(name);
  return cursiv::test::readFile(path);
}

// Every document this language ships, parsed clean -- the ctest's own check
// of the corpus, independent of what the cli lane happens to point at.
void corpus() {
  const std::string example1 = load_example("example1.ref");
  const std::string matching = load_test_doc("matching.ref");
  for (const std::string_view src :
       {std::string_view(example1), std::string_view(matching)}) {
    CHECK(!src.empty());
    const cursiv::ParseResult r = engine().parse(src, cursiv::kNoCancel);
    CHECK(r.accepted && !r.cst().recovered());
    CHECK(static_cast<bool>(r) && r.diagnostics.empty());
    ast::Program* const program = r.valueAs<ast::Program>();
    CHECK(program != nullptr && !program->items.empty());
  }
}

// The shipped sample, read structurally: two definitions, the first an
// entry point calling the second, itself four pattern sentences deep.
void ast_example1() {
  const std::string src = load_example("example1.ref");
  const cursiv::ParseResult r = engine().parse(src, cursiv::kNoCancel);
  CHECK(r.accepted && !r.cst().recovered());
  ast::Program* const program = r.valueAs<ast::Program>();
  CHECK(program != nullptr && program->items.size() == 2);
  if (program == nullptr || program->items.size() != 2) return;

  const ast::FunctionDef* const go =
      cursiv::ast_cast<ast::FunctionDef>(program->items[0]);
  CHECK(go != nullptr && go->entry && go->name == "Go");
  CHECK(go != nullptr && go->sentences.size() == 1);
  if (go != nullptr && go->sentences.size() == 1) {
    ast::Sentence* const s = go->sentences[0];
    CHECK(s->pattern.empty() && s->conditions.empty() && s->ending == nullptr);
    CHECK(s->result.size() == 1);
    const ast::Call* const prout =
        s->result.size() == 1 ? cursiv::ast_cast<ast::Call>(s->result[0])
                              : nullptr;
    CHECK(prout != nullptr && prout->body.size() == 2);
  }

  const ast::FunctionDef* const pal =
      cursiv::ast_cast<ast::FunctionDef>(program->items[1]);
  CHECK(pal != nullptr && !pal->entry && pal->name == "Pal");
  CHECK(pal != nullptr && pal->sentences.size() == 4);
  if (pal != nullptr && pal->sentences.size() == 4) {
    ast::Sentence* const middle = pal->sentences[2];
    CHECK(middle->pattern.size() == 3);
    const ast::Variable* const first =
        middle->pattern.size() == 3
            ? cursiv::ast_cast<ast::Variable>(middle->pattern[0])
            : nullptr;
    CHECK(first != nullptr && first->kind == ast::VarKind::s &&
          first->index == "1");
  }
}

// A condition and a nested-block ending, both read structurally.
void ast_condition_and_block_ending() {
  const cursiv::ParseResult r = engine().parse(
      "F { e.1, e.1 : { 1 = True; e.2 = False; } }", cursiv::kNoCancel);
  CHECK(r.accepted && !r.cst().recovered());
  ast::Program* const program = r.valueAs<ast::Program>();
  const ast::FunctionDef* const f =
      program != nullptr && !program->items.empty()
          ? cursiv::ast_cast<ast::FunctionDef>(program->items[0])
          : nullptr;
  CHECK(f != nullptr && f->sentences.size() == 1);
  if (f == nullptr || f->sentences.size() != 1) return;
  ast::Sentence* const s = f->sentences[0];
  CHECK(s->conditions.empty());
  CHECK(s->result.empty() && s->ending != nullptr);
  if (s->ending != nullptr) {
    CHECK(s->ending->arg.size() == 1);
    CHECK(s->ending->sentences.size() == 2);
  }
}

// Refal-5 language definition, sections 1.2-1.4 and syntax summary B.
void native_followup() {
  for (const auto source : {"F { (s.1 (e.2)) = (s.1) <G (e.2)>; }",
                            "F { = () (()) <* 3 <+ 1 2>>; }",
                            R"ref(F { = 'a\'b\xAF' "a\"b\n"; })ref"})
    CHECK(accepts(source));
  for (const auto source :
       {"F { <G> = True; }", "F { e.1, e.1 : <G> = True; }", "F { = <>; }",
        "F { = < G>; }", "F { s. 1 = True; }", R"ref(F { = \n; })ref",
        R"ref(F { = '\s'; })ref", "F { = 'line\ntransfer'; }"})
    CHECK(!accepts(source));
  const auto language = cursiv::createLanguage<refal::RefalCoreServices,
                                               refal::RefalSharedCoreServices,
                                               refal::install_core_module>();
  for (const auto source :
       {"F { = 4294967295; }", "\"QuotedName\" { = True; }"})
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  for (const auto source :
       {"F { = 4294967296; }", "\"Not a name\" { = True; }",
        "$EXTERNAL \"Not a name\";", "F { = <\"Not a name\">; }"})
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  const std::string source =
      R"ref(F { = (123 "123" '123' "a\"b" '\xAF'); })ref";
  const auto r = engine().parse(source, cursiv::kNoCancel);
  const auto* root = r.valueAs<ast::Program>();
  const auto* f = root && root->items.size() == 1
                      ? cursiv::ast_cast<ast::FunctionDef>(root->items[0])
                      : nullptr;
  const auto* sentence =
      f && f->sentences.size() == 1 ? f->sentences[0] : nullptr;
  const auto* group = sentence && sentence->result.size() == 1
                          ? cursiv::ast_cast<ast::Group>(sentence->result[0])
                          : nullptr;
  CHECK(r.accepted && !r.cst().recovered() && r.cst().text() == source &&
        group && group->body.size() == 5);
  if (group && group->body.size() == 5) {
    CHECK(cursiv::ast_cast<ast::NumberSymbol>(group->body[0]) != nullptr);
    CHECK(cursiv::ast_cast<ast::Symbol>(group->body[1]) != nullptr &&
          !cursiv::ast_cast<ast::NumberSymbol>(group->body[1]) &&
          !cursiv::ast_cast<ast::Characters>(group->body[1]));
    const auto* chars = cursiv::ast_cast<ast::Characters>(group->body[2]);
    const auto* word = cursiv::ast_cast<ast::Symbol>(group->body[3]);
    const auto* byte = cursiv::ast_cast<ast::Characters>(group->body[4]);
    CHECK(chars && chars->text == "123" && chars->parent == group);
    CHECK(word && word->text == "a\"b");
    CHECK(byte && byte->text.size() == 1 &&
          static_cast<unsigned char>(byte->text[0]) == 0xAF);
  }
}

void column_one_comments() {
  for (const auto source :
       {"* first\nF { = True; }", "\n* after empty line\nF { = True; }",
        " \t\n\t\n* after blank lines\nF { = True; }",
        "F { =\n* inside function\n<* 3 4>; }",
        "F { = True; }\r\n* trailing CRLF comment",
        "/* block\n* still block\n*/ F { = 'a*text' \"*symbol\"; }"}) {
    const bool clean = accepts(source);
    if (!clean)
      std::cerr << "refal: column-one comment rejected: " << source << '\n';
    CHECK(clean);
  }
  for (const auto source :
       {" * indented first line\nF { = True; }",
        "\t* indented first line\nF { = True; }",
        "\n * indented later line\nF { = True; }",
        "F { = True; } * inline\nG { = False; }", "F { = True * inline\n; }"}) {
    const bool clean = accepts(source);
    if (clean)
      std::cerr << "refal: non-column-one comment accepted: " << source << '\n';
    CHECK(!clean);
  }

  const std::string_view source =
      "* initial\r\n \t\r\n* before F\r\nF { =\r\n"
      "* inside F\r\n<* 3 4> 'a*text' \"*symbol\"; }\r\n"
      "* before G\r\nG { = False; }\r\n* trailing";
  const auto parsed = engine().parse(source, cursiv::kNoCancel);
  const auto* program = parsed.valueAs<ast::Program>();
  CHECK(parsed.accepted && !parsed.cst().recovered() &&
        parsed.diagnostics.empty());
  CHECK(parsed.cst().text() == source);
  CHECK(program && program->items.size() == 2);
  if (!program || program->items.size() != 2) return;
  const auto* f = cursiv::ast_cast<ast::FunctionDef>(program->items[0]);
  const auto* g = cursiv::ast_cast<ast::FunctionDef>(program->items[1]);
  CHECK(f && f->name == "F" && f->parent == program &&
        f->sentences.size() == 1);
  CHECK(g && g->name == "G" && g->parent == program);
  if (!f || f->sentences.size() != 1) return;
  const auto* sentence = f->sentences[0];
  CHECK(sentence->parent == f && sentence->result.size() == 3);
  if (sentence->result.size() != 3) return;
  const auto* call = cursiv::ast_cast<ast::Call>(sentence->result[0]);
  const auto* chars = cursiv::ast_cast<ast::Characters>(sentence->result[1]);
  const auto* word = cursiv::ast_cast<ast::Symbol>(sentence->result[2]);
  CHECK(call && call->parent == sentence && call->body.size() == 3);
  CHECK(chars && chars->text == "a*text" && chars->parent == sentence);
  CHECK(word && word->text == "*symbol" && word->parent == sentence);
  if (call && call->body.size() == 3) {
    const auto* op = cursiv::ast_cast<ast::Symbol>(call->body[0]);
    CHECK(op && op->text == "*" && op->parent == call);
  }
}

}  // namespace

int main() {
  native_followup();
  column_one_comments();
  accepted_texts();
  refused_texts();
  corpus();
  ast_example1();
  ast_condition_and_block_ending();
  return cursiv::test::report("refal_grammar_test");
}
