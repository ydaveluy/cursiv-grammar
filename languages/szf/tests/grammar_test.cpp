// The smoke test of the language: build the container the way a workspace
// does, parse every file of example/, and check each tree.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "szf/CoreServices.hpp"
#include "szf/ast.hpp"

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;

  std::vector<fs::path> files;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file()) files.push_back(entry.path());
  std::sort(files.begin(), files.end());
  REQUIRE(!files.empty());

  const auto language =
      cursiv::createLanguage<szf::SzfCoreServices, szf::SzfSharedCoreServices,
                             szf::install_core_module>();

  for (const fs::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<szf::ast::File>();
    CHECK(root != nullptr);
  }

  {
    const std::string source =
        "#define $DIR my\n#include \"$DIR/part.sfz\"\n"
        "<control> default_path=My samples/\n"
        "<region> sample=Kick big.wav key=-12 gain=-1.25 // trailing comment\n"
        "<region> sample=*sine\n"
        "<sample> base64data=ab==\n//payload\n<effect> type=eq";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* file = cursiv::ast_cast<szf::ast::File>(result.value);

    REQUIRE(file);
    REQUIRE(file->elements.size() == 14);
    REQUIRE(result.nodes().size() == file->elements.size() + 1);
    for (const auto* element : file->elements) CHECK(element->parent == file);
    const auto* definition =
        cursiv::ast_cast<szf::ast::Definition>(file->elements[0]);
    const auto* include =
        cursiv::ast_cast<szf::ast::Include>(file->elements[1]);
    const auto* sample = cursiv::ast_cast<szf::ast::Opcode>(file->elements[5]);
    const auto* key = cursiv::ast_cast<szf::ast::Opcode>(file->elements[6]);
    const auto* payload =
        cursiv::ast_cast<szf::ast::Opcode>(file->elements[11]);
    REQUIRE(definition);
    CHECK(definition->name == "DIR");
    CHECK(definition->value == "my");
    REQUIRE(include);
    CHECK(include->path == "$DIR/part.sfz");
    REQUIRE(sample);
    CHECK(sample->key == "sample");
    CHECK(sample->value == "Kick big.wav");
    REQUIRE(key);
    CHECK(key->key == "key");
    CHECK(key->value == "-12");
    REQUIRE(payload);
    CHECK(payload->key == "base64data");
    CHECK(payload->value == "ab==\n//payload\n");
  }
  // The blanks inside a value belong to it, those before the next opcode, a
  // header, a comment, a directive or the end of the line do not.
  {
    const std::string source =
        "<region> a=x y/z  b=c  d=1 e=p-q r-s=t f=u \t<global> g=v $w/ x$1=2"
        " h=  #define $X 1\ni=/ / /*c*/ j=k/l//m";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* file = result.valueAs<szf::ast::File>();
    REQUIRE(file);
    std::string read;
    for (const auto* element : file->elements)
      if (const auto* opcode = cursiv::ast_cast<szf::ast::Opcode>(element))
        read +=
            std::string(opcode->key) + "[" + std::string(opcode->value) + "]";
    CHECK(read ==
          "a[x y/z]b[c]d[1]e[p-q r-s=t]f[u]g[v $w/]x$1[2]h[]i[/ /]j[k/l]");
  }
  {
    const std::string source =
        "#define $T base64data\n<sample> $T=ab==\n//notcomment\n"
        "<region> sample=*sine";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    bool preserved = false;
    for (cursiv::NodeId id = 0; id < result.cst().size(); ++id)
      preserved |= result.cst()[id].isHidden() &&
                   result.cst().text(id) == "//notcomment";

    CHECK(preserved);
  }
  for (const auto& [source, code] :
       std::vector<std::pair<std::string, std::string>>{
           {"<bad name> key=1", "sfz.header"},
           {"#unknown value", "sfz.directive"},
           {"key=1", "sfz.orphan-opcode"}}) {
    cursiv::Document document(
        cursiv::TextDocument::create("memory:sfz", "szf", 0, source));
    document.language = &language.language;
    document.parseResult = language.language.parser->parse(
        document.textDocument().getText(), cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    REQUIRE(document.parseResult.accepted);
    REQUIRE(!document.parseResult.cst().recovered());
    REQUIRE(diagnostics.size() == 1);
    REQUIRE(diagnostics[0].code);
    CHECK(diagnostics[0].code->string() == code);
    REQUIRE(diagnostics[0].range.begin <= diagnostics[0].range.end);
    CHECK(diagnostics[0].range.end <= source.size());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("szf_grammar_test");
}
