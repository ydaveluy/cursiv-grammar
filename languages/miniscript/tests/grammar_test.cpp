
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "miniscript/CoreServices.hpp"
#include "miniscript/ast.hpp"
// The smoke test of the language: every file in example/ parses clean and
// builds a Document; a few documents are read back field by field, since a
// converter that silently yields the wrong value passes every structural
// check.

#include <sstream>
#include <string>
#include <vector>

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

bool ends_with(const std::string& s, const char* suffix) {
  const std::string_view sv(s);
  const std::string_view suf(suffix);
  return sv.size() >= suf.size() && sv.substr(sv.size() - suf.size()) == suf;
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<miniscript::MiniscriptCoreServices,
                             miniscript::MiniscriptSharedCoreServices,
                             miniscript::install_core_module>();
  for (const std::string_view source :
       {"multi(2,key)", "multi_a(2,key)", "thresh(2,pk(key))",
        "multi(999999999999999999999999999999,key)", "multi(0,key)",
        "multi_a(00,key)", "thresh(0,pk(key))", "older(0)", "after(000)",
        "older(2147483648)", "after(999999999999999999999999999999)"}) {
    auto doc = language.shared->documentFactory->fromString(
        std::string(source), "file:///threshold.ms", cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    CHECK(diagnostics.size() == 1);
  }
  for (const std::string_view source :
       {"multi(1,key)", "multi_a(2,key1,key2)", "thresh(1,pk(key))",
        "multi(0001,key)", "thresh(01,pk(key))", "older(0001)",
        "after(2147483647)", "older(0000000000002147483647)"}) {
    auto doc = language.shared->documentFactory->fromString(
        std::string(source), "file:///threshold-ok.ms", cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    CHECK(diagnostics.empty());
  }
  for (const std::string_view key :
       {"pk", "older", "and_v", "multi_a", "0", "1", "123",
        "0000000000000000000000000000000000000000000000000000000000000000",
        "[deadbeef/44h/0h]xpub/*", "key/<0;1>/*"}) {
    const std::string source = "pk(" + std::string(key) + ")";
    const auto parse = cursiv::test::expectCleanParse(*language.language.parser,
                                                      source, source);
    const auto* document = parse.valueAs<miniscript::ast::Document>();
    const auto* expression =
        document ? cursiv::ast_cast<miniscript::ast::KeyExpression>(
                       document->expression)
                 : nullptr;

    REQUIRE(expression);
    CHECK(expression->key == key);
  }
  for (const auto* op : {"sha256", "hash256", "hash160", "ripemd160"}) {
    const bool wide =
        std::string_view(op) == "sha256" || std::string_view(op) == "hash256";
    const std::string payload(wide ? 64 : 40, '0');
    const std::string source = std::string(op) + "(" + payload + ")";
    const auto parse = cursiv::test::expectCleanParse(*language.language.parser,
                                                      source, source);
    const auto* document = parse.valueAs<miniscript::ast::Document>();
    const auto* expression =
        document ? cursiv::ast_cast<miniscript::ast::HashExpression>(
                       document->expression)
                 : nullptr;

    REQUIRE(expression);
    CHECK(expression->hash == payload);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "multi(1,key0,key1,key2,key3,key4,key5,key6,key7,key8,key9,key10,key11,"
        "key12,key13,key14,key15,key16,key17,key18,key19,key20)");

    const auto* doc = r.valueAs<miniscript::ast::Document>();
    const auto* multi =
        doc ? cursiv::ast_cast<miniscript::ast::MultisigExpression>(
                  doc->expression)
            : nullptr;
    REQUIRE(multi);
    CHECK(multi->keys.size() == 21);
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "multi(1,key0,key1,key2,key3,key4,key5,key6,key7,key8,key9,key10,key11,"
        "key12,key13,key14,key15,key16,key17,key18,key19,key20)",
        "file:///audit.ms", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<miniscript::MiniscriptCoreServices,
                             miniscript::MiniscriptSharedCoreServices,
                             miniscript::install_core_module>();

  for (const std::string& path : split(CURSIV_SAMPLES, ',')) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<miniscript::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;
    REQUIRE(doc.expression != nullptr);

    if (ends_with(path, "/multisig.ms")) {
      REQUIRE(doc.expression->type ==
              &cursiv::kAstTypeTag<miniscript::ast::MultisigExpression>);
      const auto& multisig =
          *static_cast<const miniscript::ast::MultisigExpression*>(
              doc.expression);
      REQUIRE(!multisig.isMultiA);
      CHECK(multisig.threshold == "2");
      REQUIRE(multisig.keys.size() == 3);
      CHECK(multisig.keys[0].substr(0, 2) == "02");
    }

    if (ends_with(path, "/taproot.ms")) {
      REQUIRE(doc.expression->type ==
              &cursiv::kAstTypeTag<miniscript::ast::MultisigExpression>);
      const auto& multisig =
          *static_cast<const miniscript::ast::MultisigExpression*>(
              doc.expression);
      REQUIRE(multisig.isMultiA);
      REQUIRE(multisig.keys.size() == 3);
    }

    if (ends_with(path, "/wrappers.ms")) {
      REQUIRE(doc.expression->type ==
              &cursiv::kAstTypeTag<miniscript::ast::WrappedExpression>);
      const auto& wrapped =
          *static_cast<const miniscript::ast::WrappedExpression*>(
              doc.expression);
      CHECK(wrapped.wrappers == "sdv");
      REQUIRE(wrapped.inner != nullptr);
      REQUIRE(wrapped.inner->type ==
              &cursiv::kAstTypeTag<miniscript::ast::TimeExpression>);
      const auto& time =
          *static_cast<const miniscript::ast::TimeExpression*>(wrapped.inner);
      CHECK(time.op == miniscript::ast::TimeOp::older);
      CHECK(time.value == "1");
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("miniscript_grammar_test");
}
