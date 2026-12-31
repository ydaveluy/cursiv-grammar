

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "python/CoreServices.hpp"
#include "python/ast.hpp"
// The smoke test of the language: every file in example/ parses clean and
// builds a Module.

#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> parts;
  std::stringstream ss(s);
  std::string item;
  while (std::getline(ss, item, sep))
    if (!item.empty()) parts.push_back(item);
  return parts;
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<python::PythonCoreServices,
                                               python::PythonSharedCoreServices,
                                               python::install_core_module>();
  for (const auto* source : {"x\n=1\n",
                             "x=1+\n2\n",
                             "x=[,]\n",
                             "x=(a,,)\n",
                             "x=a,,\n",
                             "x=a[b,,]\n",
                             "for a,, in b: pass\n",
                             "try: pass\nexcept A,,: pass\n",
                             "match x:\n case C(,): pass\n",
                             "match x:\n case 1 |: pass\n",
                             "def f(,a): pass\n",
                             "def f(a,/,,b): pass\n",
                             "def f(*): pass\n",
                             "def f(*,**kw): pass\n",
                             "x=lambda ,a:a\n",
                             "def f(if): pass\n",
                             "class True: pass\n",
                             "x=f\"{a!foo}\"\n",
                             "x=f\"{a! r}\"\n",
                             "a:=1\n",
                             "x=f\"a\nb\"\n",
                             "match x:\n case {**_}: pass\n",
                             "try: pass\nexcept A,B as x: pass\n",
                             "  x=1\n",
                             "x=1\n  y=2\n"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const auto* source : {"def f(a=1,b): pass\n",
                             "def f(a=1,/,b): pass\n",
                             "def f(a,a): pass\n",
                             "def f(*a=1): pass\n",
                             "def f(**a=1): pass\n",
                             "def f(a: *tuple[int]): pass\n",
                             "x=b\"é\"\n",
                             "x=b\"a\" \"b\"\n",
                             "1=2\n",
                             "f()=2\n",
                             "a,*b,*c=x\n",
                             "a,b+=x\n",
                             "a,b:int=x\n",
                             "del 1\n",
                             "for f() in x: pass\n",
                             "x=[a for 1 in b]\n",
                             "with x as 1: pass\n",
                             "try: pass\nexcept A: pass\nexcept* B: pass\n",
                             "try: pass\nexcept*: pass\n",
                             "try: pass\nexcept: pass\nexcept A: pass\n",
                             "f(a=1,a=2)\n",
                             "f(x=1, y)\n",
                             "f(**kwargs, y)\n",
                             "f(**kwargs, *args)\n",
                             "f(x=1, *args, y)\n",
                             "class C(metaclass=M, Base): pass\n",
                             "class C(**options, *bases): pass\n",
                             "class C(metaclass=M, **options, metaclass=N): pass\n",
                             "*a\n",
                             "x=\"\\x1\"\n",
                             "x=\"\\u123\"\n",
                             "x=\"\\U00110000\"\n",
                             "match x:\n case f\"hi\": pass\n",
                             "match x:\n case t\"hi\": pass\n",
                             "match x:\n case [*a,*b]: pass\n",
                             "match x:\n case (*a,*_): pass\n",
                             "match x:\n case *a,*b: pass\n",
                             "match x:\n case [a]|[b]: pass\n",
                             "match x:\n case [a, a]: pass\n",
                             "match x:\n case {'a': P(a), **a}: pass\n",
                             "match x:\n case [x] as x: pass\n"}) {
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  }
  for (const auto* source :
       {"x=(1\n+2)\n", "x=1+\\\n2\n", "def f(**kw,): pass\n",
        "f(x, *a, y, b=1, *c, d=2, **e, f=3, **g,)\n",
        "class C(Base, metaclass=M, *bases, **options): pass\n",
        "class C(Selected := Base): pass\n",
        "x=lambda **kw,:kw\n", "def f(*,a,b=1,**kw,): pass\n",
        "x=b\"a\" br\"b\"\n", "x=\"\\uD800\"\n", "x=\"\\U0010FFFF\"\n",
        "x=\"\\q\"\n", "x=f\"{1+\n2}\"\n", "x=[a:=1]\n",
        "match a:=1:\n case 1: pass\n", "   # c\nx=1\n",
        "match x:\n case [*a,[*b]]: pass\n", "match x:\n case (1,*_): pass\n",
        "match x:\n case [a,b]|P(x=b,y=a): pass\n",
        "match x:\n case ([a]|P(a), [b] as whole): pass\n",
        "match x:\n case [a]|[𝑎]: pass\n", "\n\n# a\n  # b\n\n\t# c\nx=1\n"}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  // A `#` that starts a chunk of an f-string or t-string is text; inside a
  // replacement field it still starts a comment.
  for (const auto* source :
       {"x=f'#'\n", "x=t'#'\n", "x=rf'#'\n", "x=f\"\"\"#\"\"\"\n",
        "x=f'{a}#{b}'\n", "x=f'{a:#x}'\n", "x=f'{a!r:#}'\n", "x=f'{a:{b}#}'\n",
        "x=f'''{a # c\n}'''\n", "x=f'''{ a # c\n!r # d\n:>4}'''\n",
        "x=f'{ a = !r : } '\n"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  // A line that starts inside an interpolated string does not end a block.
  for (const auto* source :
       {"if 1:\n    x = f\"a\\\n{b}\"\n    y = 1\nz = 1\n",
        "if 1:\n    x = f'{a}\\\n{b}'\n    y = 1\nz = 1\n",
        "if 1:\n    x = f\"\"\"a\n{b}\n\"\"\"\n    y = 1\nz = 1\n",
        "if 1:\n    x = f\"\"\"{a}\n  # {b}\n#\n\"\"\"\n    y = 1\nz = 1\n",
        "if 1:\n    x = f'''\n{b} c\n'''\n    y = 1\nz = 1\n",
        "if 1:\n    x = t\"\"\"{b}\n\"\"\"\n    y = 1\nz = 1\n",
        "if 1:\n    x = rf'''a\n{b:{c}}\n{d!r}'''\n    y = 1\nz = 1\n",
        "if 1:\n    x = Rt\"\"\"\n\"\"\"\n    y = 1\nz = 1\n"}) {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  source, source);
    const auto* m = r.valueAs<python::ast::Module>();
    const auto* block = m && m->body.size() == 2
                            ? cursiv::ast_cast<python::ast::IfStmt>(m->body[0])
                            : nullptr;

    REQUIRE(block);
    CHECK(block->body.size() == 2);
  }
  {
    const auto r =
        language.language.parser->parse("x=f'# {a:#x} #'\n", cursiv::kNoCancel);
    const python::ast::IStr* str = nullptr;
    for (const auto* node : r.nodes())
      if (const auto* p = cursiv::ast_cast<python::ast::IStr>(node)) str = p;
    REQUIRE(str);
    REQUIRE(str->parts.size() == 3);
    const auto* head = std::get_if<std::string_view>(&str->parts[0]);
    const auto* field = std::get_if<python::ast::ReplField*>(&str->parts[1]);
    const auto* tail = std::get_if<std::string_view>(&str->parts[2]);
    REQUIRE(head);
    CHECK(*head == "# ");
    REQUIRE(tail);
    CHECK(*tail == " #");
    REQUIRE(field);
    REQUIRE((*field)->formatSpec.size() == 1);
    const auto* spec = std::get_if<std::string_view>(&(*field)->formatSpec[0]);
    REQUIRE(spec);
    CHECK(*spec == "#x");
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "def f(a, /, b=1, *args: *tuple[int, ...], c, d=2, **kw,): pass\n");
    const auto* m = r.valueAs<python::ast::Module>();
    const auto* f = m && m->body.size() == 1
                        ? cursiv::ast_cast<python::ast::FunctionDef>(m->body[0])
                        : nullptr;
    const auto* p = f ? f->params : nullptr;

    REQUIRE(p);
    REQUIRE(p->posonly.size() == 1);
    CHECK(p->posonly[0]->name == "a");
    REQUIRE(p->args.size() == 1);
    CHECK(p->args[0]->name == "b");
    REQUIRE(p->vararg);
    CHECK(p->vararg->name == "args");
    REQUIRE(cursiv::ast_cast<python::ast::StarredExpr>(p->vararg->annotation));
    REQUIRE(p->kwonly.size() == 2);
    CHECK(p->kwonly[0]->name == "c");
    CHECK(p->kwonly[1]->name == "d");
    REQUIRE(p->kwarg);
    CHECK(p->kwarg->name == "kw");
  }
  // Only a `/` of the list itself makes the parameters before it positional.
  {
    struct Case {
      std::string_view source;
      std::size_t posonly, args;
    };
    for (const auto& [source, posonly, args] :
         {Case{"def f(a, b): pass\n", 0, 2},
          Case{"def f(a, b, /): pass\n", 2, 0},
          Case{"def f(a, b=(1, 2), /, c=3): pass\n", 2, 1},
          Case{"def f(a, b=(1 / 2), c=')/'): pass\n", 0, 3},
          Case{"def f(a, # )\n b, # /)\n /, c): pass\n", 2, 1},
          Case{"def f(a, # /)\n b=\")\"): pass\n", 0, 2},
          Case{"x = (lambda a, b: a) / 2\n", 0, 2},
          Case{"x = lambda a, b: a / b\n", 0, 2},
          Case{"x = lambda a, b, /, c: a / b\n", 2, 1}}) {
      const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                    source, source);
      const python::ast::Params* params = nullptr;
      for (const auto* node : r.nodes())
        if (const auto* p = cursiv::ast_cast<python::ast::Params>(node))
          params = p;

      REQUIRE(params);
      CHECK(params->posonly.size() == posonly);
      CHECK(params->args.size() == args);
    }
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "match x:\n case [a,*_]: pass\n");
    const python::ast::MatchStar* star = nullptr;
    for (const auto* node : r.nodes())
      if (const auto* p = cursiv::ast_cast<python::ast::MatchStar>(node))
        star = p;

    REQUIRE(star);
    CHECK(star->name.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "x=f\"{a:=1}\"\n");
    const python::ast::ReplField* field = nullptr;
    for (const auto* node : r.nodes())
      if (const auto* p = cursiv::ast_cast<python::ast::ReplField>(node))
        field = p;

    REQUIRE(field);
    REQUIRE(cursiv::ast_cast<python::ast::Name>(field->value));
    REQUIRE(field->formatSpec.size() == 1);
    const auto* format = std::get_if<std::string_view>(&field->formatSpec[0]);
    REQUIRE(format);
    CHECK(*format == "=1");
  }
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "x = f\"{a=}\"\n");

    const auto* mod = r.valueAs<python::ast::Module>();
    REQUIRE(mod);
    REQUIRE(!mod->body.empty());
    const auto* as = cursiv::ast_cast<python::ast::AssignStmt>(mod->body[0]);
    const auto* strs =
        as ? cursiv::ast_cast<python::ast::Strings>(as->value) : nullptr;
    REQUIRE(strs);
    REQUIRE(!strs->pieces.empty());
    const auto* const* str = std::get_if<python::ast::IStr*>(&strs->pieces[0]);
    REQUIRE(str);
    REQUIRE(*str);
    REQUIRE(!(*str)->parts.empty());
    const auto* const* f =
        std::get_if<python::ast::ReplField*>(&(*str)->parts[0]);
    REQUIRE(f);
    REQUIRE(*f);
    CHECK((*f)->debug);
  }
  {
    const std::string text = R"py(
escaped = '''a\'''b'''
quoted = f'''a'{value}''b'''
template = t"""a"{value}""b"""
raw = rf"\N{value}"
raw_template = rt'''\N{value}'''
raw_format = rf"{value:\N{width}}"
named = f"\N{DEGREE SIGN}"
backslash = f"\{value}"
class Derived(*bases, **options): pass
type Variadic[*Ts = *tuple[int, str]] = tuple[*Ts]
match value:
    case {"a": x,}: pass
    case {"a": x, **rest,}: pass
)py";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    unsigned escaped = 0, strings = 0, raw = 0, named = 0, formats = 0,
             bases = 0, defaults = 0, mappings = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* str = cursiv::ast_cast<python::ast::Str>(node))
        escaped += str->text == "'''a\\'''b'''";
      if (const auto* str = cursiv::ast_cast<python::ast::IStr>(node)) {
        if (str->parts.size() == 2) {
          const auto* head = std::get_if<std::string_view>(&str->parts[0]);
          const auto* field =
              std::get_if<python::ast::ReplField*>(&str->parts[1]);
          raw += str->isRaw && head && *head == "\\N" && field && *field;
        }
        if (str->parts.size() == 1) {
          const auto* head = std::get_if<std::string_view>(&str->parts[0]);
          named += !str->isRaw && head && *head == "\\N{DEGREE SIGN}";
        }
        if (str->parts.size() == 3) {
          const auto* head = std::get_if<std::string_view>(&str->parts[0]);
          const auto* tail = std::get_if<std::string_view>(&str->parts[2]);
          strings += head && tail &&
                     ((*head == "a'" && *tail == "''b") ||
                      (*head == "a\"" && *tail == "\"\"b"));
        }
      }
      if (const auto* cls = cursiv::ast_cast<python::ast::ClassDef>(node))
        bases += cls->bases.size() == 1 &&
                 cursiv::ast_cast<python::ast::StarredExpr>(cls->bases[0]);
      if (const auto* param = cursiv::ast_cast<python::ast::TypeParam>(node))
        defaults +=
            param->isVarTuple &&
            cursiv::ast_cast<python::ast::StarredExpr>(param->defaultValue);
      if (const auto* field = cursiv::ast_cast<python::ast::ReplField>(node)) {
        if (field->formatSpec.size() == 2) {
          const auto* head =
              std::get_if<std::string_view>(&field->formatSpec[0]);
          const auto* nested =
              std::get_if<python::ast::ReplField*>(&field->formatSpec[1]);
          formats += head && *head == "\\N" && nested && *nested;
        }
      }
      if (const auto* mapping =
              cursiv::ast_cast<python::ast::MatchMapping>(node))
        mappings += mapping->items.size() == 1;
    }
    CHECK(escaped == 1);
    CHECK(strings == 2);
    CHECK(raw == 2);
    CHECK(named == 1);
    CHECK(formats == 1);
    CHECK(bases == 1);
    CHECK(defaults == 1);
    CHECK(mappings == 2);
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<python::PythonCoreServices,
                                               python::PythonSharedCoreServices,
                                               python::install_core_module>();

  std::vector<std::string> paths = split(CURSIV_SAMPLES, ',');
  const std::vector<std::string> testPaths = split(CURSIV_TEST_SAMPLES, ',');
  paths.insert(paths.end(), testPaths.begin(), testPaths.end());

  for (const std::string& path : paths) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<python::ast::Module>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("python_grammar_test");
}
