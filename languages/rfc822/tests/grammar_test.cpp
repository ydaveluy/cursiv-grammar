

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "rfc822/CoreServices.hpp"
#include "rfc822/ast.hpp"
// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree. A few
// documents are read back field by field, so a converter that silently
// mis-reads text (not just one that refuses) is caught too.

#include <filesystem>
#include <string>
#include <utility>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = rfc822::ast;

bool localPartIs(const ast::AddrSpec& addr,
                 std::initializer_list<std::string_view> words) {
  if (addr.localPart.size() != words.size()) return false;
  std::size_t i = 0;
  for (const std::string_view w : words) {
    if (addr.localPart[i] != w) return false;
    ++i;
  }
  return true;
}

const ast::DomainRef* domainRefAt(const ast::AddrSpec& addr, std::size_t i) {
  if (i >= addr.domain.size()) return nullptr;
  return cursiv::ast_cast<ast::DomainRef>(addr.domain[i]);
}

// A plain address: localpart and domain read back as the words they split
// on '.', not as one undivided span.
void check_plain_address(const cursiv::Parser& parser,
                         const std::filesystem::path& dir) {
  const std::filesystem::path file = dir / "example2.rfc822";
  const std::string text = cursiv::test::readFile(file.string());
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(parser, text, file.filename().string());

  const ast::BareMailbox* const mailbox = r.valueAs<ast::BareMailbox>();
  REQUIRE(mailbox != nullptr);
  REQUIRE(mailbox->addr != nullptr);
  const ast::AddrSpec& addr = *mailbox->addr;
  REQUIRE(localPartIs(addr, {"very", "common"}));
  const ast::DomainRef* d0 = domainRefAt(addr, 0);
  const ast::DomainRef* d1 = domainRefAt(addr, 1);
  REQUIRE(addr.domain.size() == 2);
  REQUIRE(d0 != nullptr);
  CHECK(d0->name == "example");
  REQUIRE(d1 != nullptr);
  CHECK(d1->name == "com");
}

// A group of named, route-addressed mailboxes -- a shape no example in
// the corpus exercises.
void check_group(const cursiv::Parser& parser,
                 const std::filesystem::path& dir) {
  const std::filesystem::path file = dir / "group.rfc822";
  const std::string text = cursiv::test::readFile(file.string());
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(parser, text, file.filename().string());

  const ast::Group* const group = r.valueAs<ast::Group>();
  REQUIRE(group != nullptr);
  REQUIRE(group->phrase.size() == 1);
  CHECK(group->phrase[0] == "Friends");
  REQUIRE(group->mailboxes.size() == 2);

  const ast::NamedMailbox* const alice =
      cursiv::ast_cast<ast::NamedMailbox>(group->mailboxes[0]);
  REQUIRE(alice != nullptr);
  REQUIRE(alice->phrase.size() == 1);
  CHECK(alice->phrase[0] == "Alice");
  REQUIRE(alice->routeAddr != nullptr);
  CHECK(alice->routeAddr->routes.empty());
  REQUIRE(alice->routeAddr->addr != nullptr);
  REQUIRE(localPartIs(*alice->routeAddr->addr, {"alice"}));

  const ast::NamedMailbox* const bob =
      cursiv::ast_cast<ast::NamedMailbox>(group->mailboxes[1]);
  REQUIRE(bob != nullptr);
  REQUIRE(bob->phrase.size() == 1);
  CHECK(bob->phrase[0] == "Bob");
  REQUIRE(bob->routeAddr != nullptr);
  REQUIRE(bob->routeAddr->routes.size() == 1);
  const ast::DomainRef* const relay =
      bob->routeAddr->routes[0]->domain.size() == 1
          ? cursiv::ast_cast<ast::DomainRef>(
                bob->routeAddr->routes[0]->domain[0])
          : nullptr;
  REQUIRE(relay != nullptr);
  CHECK(relay->name == "relay");
}

// A double-quoted local part: delimiters and quoted-pair escapes are decoded.
void check_quoted_local(const cursiv::Parser& parser,
                        const std::filesystem::path& dir) {
  const std::filesystem::path file = dir / "quoted-local.rfc822";
  const std::string text = cursiv::test::readFile(file.string());
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(parser, text, file.filename().string());

  const ast::BareMailbox* const mailbox = r.valueAs<ast::BareMailbox>();
  REQUIRE(mailbox != nullptr);
  REQUIRE(mailbox->addr != nullptr);
  CHECK(localPartIs(*mailbox->addr, {"quoted\"part"}));
}

// A bracketed domain literal.
void check_domain_literal(const cursiv::Parser& parser,
                          const std::filesystem::path& dir) {
  const std::filesystem::path file = dir / "domain-literal.rfc822";
  const std::string text = cursiv::test::readFile(file.string());
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(parser, text, file.filename().string());

  const ast::BareMailbox* const mailbox = r.valueAs<ast::BareMailbox>();
  const ast::DomainLiteral* const lit =
      (mailbox != nullptr && mailbox->addr != nullptr &&
       mailbox->addr->domain.size() == 1)
          ? cursiv::ast_cast<ast::DomainLiteral>(mailbox->addr->domain[0])
          : nullptr;
  REQUIRE(lit != nullptr);
  CHECK(lit->text == "192.168.1.1");
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<rfc822::Rfc822CoreServices,
                                               rfc822::Rfc822SharedCoreServices,
                                               rfc822::install_core_module>();
  for (const auto& [text, value] :
       {std::pair<std::string_view, std::string_view>{"\"a\r\n b\"@example.org",
                                                      "a b"},
        {"\"a\r\n\t b\"@example.org", "a\t b"},
        {"\"a\\\r\n b\"@example.org", "a\r\nb"}}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* mailbox = parsed.valueAs<rfc822::ast::BareMailbox>();

    REQUIRE(mailbox);
    REQUIRE(mailbox->addr);
    CHECK(localPartIs(*mailbox->addr, {value}));
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "a@[one\r\n two]");
    const auto* mailbox = parsed.valueAs<rfc822::ast::BareMailbox>();
    const auto* domain =
        mailbox && mailbox->addr && mailbox->addr->domain.size() == 1
            ? cursiv::ast_cast<rfc822::ast::DomainLiteral>(
                  mailbox->addr->domain[0])
            : nullptr;

    REQUIRE(domain);
    CHECK(domain->text == "one two");
  }
  for (const auto* text :
       {"Friends: ,a@example.org,,b@example.net,;", "Friends: ,,,;",
        "Friends: a@example.org,;", "Name<,@one,,@two,:a@example.org>"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto checked =
        cursiv::test::validationHelper(language.language, text);

    CHECK(checked.diagnostics.empty());
  }
  for (const std::string_view text :
       {R"(a(one\)two)@example.com)", R"(a(one\(two)@example.com)",
        R"(a(one\\two)@example.com)",
        R"(a(outer(inner\)tail) end)@example.com)"}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* mailbox = result.valueAs<rfc822::ast::BareMailbox>();

    REQUIRE(mailbox);
    REQUIRE(mailbox->addr);
    REQUIRE(localPartIs(*mailbox->addr, {"a"}));
    CHECK(mailbox->addr->domain.size() == 2);
  }
  for (const std::string_view text :
       {"Friends: Alice<a@example.com>Bob<b@example.org>;",
        "Friends: Alice<a@example.com>(,)Bob<b@example.org>;",
        "Friends: Alice<@one,@two:a@example.com>Bob<b@example.org>;"}) {
    cursiv::test::expectCleanParse(*language.language.parser, text, text);

    const auto checked =
        cursiv::test::validationHelper(language.language, std::string(text));
    REQUIRE(checked.diagnostics.size() == 1);
    REQUIRE(checked.diagnostics[0].code);
    REQUIRE(checked.diagnostics[0].code->isString());
    CHECK(checked.diagnostics[0].code->string() == "rfc822.separator");
    CHECK(checked.diagnostics[0].range.begin == text.find("Bob"));
    CHECK(checked.diagnostics[0].range.end == text.find(';'));
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "<foo@example.org>");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "\"a.b\"@example.org");
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "Friends: a@example.org, b@example.com;");

    const auto* group = r.valueAs<rfc822::ast::Group>();
    REQUIRE(group);
    CHECK(group->mailboxes.size() == 2);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "<@a.example,@b.example:user@example.org>");

    const auto* mailbox = r.valueAs<rfc822::ast::NamedMailbox>();
    REQUIRE(mailbox);
    REQUIRE(mailbox->routeAddr);
    CHECK(mailbox->routeAddr->routes.size() == 2);
  }
}

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language = cursiv::createLanguage<rfc822::Rfc822CoreServices,
                                               rfc822::Rfc822SharedCoreServices,
                                               rfc822::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;
  const std::filesystem::path dir(CURSIV_EXAMPLE_DIR);
  const std::filesystem::path test_dir(CURSIV_TEST_DIR);

  int total = 0;

  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(dir)) {
    if (!entry.is_regular_file()) continue;
    const std::filesystem::path& file = entry.path();
    ++total;

    const std::string text = cursiv::test::readFile(file.string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text, file.filename().string());

    const cursiv::AstNode* const root = result.value;
    CHECK(root != nullptr &&
          root->type->derivesFrom(&cursiv::kAstTypeTag<ast::Address>));
  }

  REQUIRE(total != 0);

  check_plain_address(parser, dir);
  check_group(parser, test_dir);
  check_quoted_local(parser, test_dir);
  check_domain_literal(parser, test_dir);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("rfc822_grammar_test");
}
