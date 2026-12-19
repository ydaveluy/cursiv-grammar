#pragma once
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "inf/CoreServices.hpp"
#include "inf/Values.hpp"
namespace audit_regressions {
inline void run() {
  const auto language =
      cursiv::createLanguage<inf::InfCoreServices, inf::InfSharedCoreServices,
                             inf::install_core_module>();
  const std::string source =
      "\ufeff[ spaced ] ignored\n"
      "a,b=c,,\n"
      "=,\n"
      "\"a,b\"=pre\"mid\"post,\"a\"\"b\",a \"b\" c\n"
      "k=one \\ ;comment\r\n  two\n"
      "q=\"unterminated\n"
      "unicode=é測試😀\n"
      "empty=;comment\n"
      "[ spaced ]\nx=1\n"
      "\x1a"
      "[Ignored]\ny=2\n";
  cursiv::Document document(
      cursiv::TextDocument::create("memory:inf", "inf", 0, source));
  document.language = &language.language;
  document.parseResult = language.language.parser->parse(
      document.textDocument().getText(), cursiv::kNoCancel);
  const auto& parsed = document.parseResult;
  CHECK(parsed.accepted && !parsed.cst().recovered() &&
        parsed.diagnostics.empty());
  const auto* root = cursiv::ast_cast<inf::ast::Document>(parsed.value);
  CHECK(root && root->has_bom && root->preamble.empty() &&
        root->sections.size() == 2);
  if (root && root->sections.size() == 2) {
    const auto* section = root->sections[0];
    CHECK(section->name == " spaced " && section->closing == "] ignored" &&
          section->parent == root);
    CHECK(section->lines.size() == 7 && root->sections[1]->lines.size() == 1);
    CHECK(root->trailer ==
          "\x1a"
          "[Ignored]\ny=2\n");
    if (section->lines.size() == 7) {
      const auto value = [&](const inf::ast::Item* item) {
        return inf::decode_value(*item, parsed.cst());
      };
      const auto* plain = section->lines[0];
      CHECK(!plain->key && plain->fields.size() == 4 &&
            plain->parent == section);
      if (plain->fields.size() == 4) {
        CHECK(value(plain->fields[0]) == "a" &&
              value(plain->fields[1]) == "b=c" &&
              value(plain->fields[2]).empty() &&
              value(plain->fields[3]).empty());
        CHECK(plain->fields[1]->raw == "b=c" &&
              plain->fields[1]->parent == plain);
      }
      const auto* emptyKey = section->lines[1];
      CHECK(emptyKey->key && value(emptyKey->key).empty() &&
            emptyKey->fields.size() == 2);
      const auto* mixed = section->lines[2];
      CHECK(mixed->key && value(mixed->key) == "a,b" &&
            mixed->fields.size() == 3);
      if (mixed->fields.size() == 3)
        CHECK(value(mixed->fields[0]) == "premidpost" &&
              value(mixed->fields[1]) == "a\"b" &&
              value(mixed->fields[2]) == "ab c");
      CHECK(value(section->lines[3]->fields[0]) == "onetwo");
      CHECK(value(section->lines[4]->fields[0]) == "unterminated");
      CHECK(value(section->lines[5]->fields[0]) == "é測試😀");
      CHECK(value(section->lines[6]->fields[0]).empty());
    }
  }
  std::vector<cursiv::Diagnostic> diagnostics;
  language.language.documentValidator->validateDocument(document, diagnostics,
                                                        cursiv::kNoCancel);
  CHECK(diagnostics.empty());
  for (const std::string& invalid : std::vector<std::string>{
           "before=value\n[S]\nk=v\n", "[" + std::string(256, 's') + "]\n"}) {
    cursiv::Document bad(
        cursiv::TextDocument::create("memory:inf", "inf", 0, invalid));
    bad.language = &language.language;
    bad.parseResult = language.language.parser->parse(
        bad.textDocument().getText(), cursiv::kNoCancel);
    CHECK(bad.parseResult.accepted && !bad.parseResult.cst().recovered() &&
          bad.parseResult.diagnostics.empty());
    diagnostics.clear();
    language.language.documentValidator->validateDocument(bad, diagnostics,
                                                          cursiv::kNoCancel);
    const auto expected =
        invalid[0] == '[' ? "inf.section-length" : "inf.section";
    bool found = false;
    for (const auto& d : diagnostics)
      if (d.code && d.code->string() == expected) {
        found = true;
        CHECK(d.range.begin < d.range.end && d.range.end <= invalid.size());
      }
    CHECK(found);
  }
  for (const std::string& ending :
       {std::string("\r\n"), std::string("\r"), std::string("\n")}) {
    const std::string source =
        "[Native]" + ending + "key=first\\ ; folded comment" + ending +
        "  second" + ending + "token=%str;key%,tail ; comment" + ending +
        "next=last" + ending;
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* doc = result.valueAs<inf::ast::Document>();
    CHECK(result.accepted && !result.cst().recovered() &&
          result.diagnostics.empty() && doc && doc->sections.size() == 1 &&
          doc->sections[0]->lines.size() == 3);
    if (doc && doc->sections.size() == 1 &&
        doc->sections[0]->lines.size() == 3) {
      const auto& lines = doc->sections[0]->lines;
      CHECK(lines[0]->fields.size() == 1 &&
            inf::decode_value(*lines[0]->fields[0], result.cst()) ==
                "firstsecond");
      CHECK(lines[1]->fields.size() == 2 &&
            lines[1]->fields[0]->raw == "%str;key%" &&
            inf::decode_value(*lines[1]->fields[0], result.cst()) ==
                "%str;key%");
      CHECK(lines[2]->key && lines[2]->key->raw == "next" &&
            lines[2]->fields.size() == 1 && lines[2]->fields[0]->raw == "last");
    }
  }
  {
    const std::string invalidUtf8 = "[Native]\nkey=\xc3\n";
    const auto parsed =
        language.language.parser->parse(invalidUtf8, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
}
}  // namespace audit_regressions
