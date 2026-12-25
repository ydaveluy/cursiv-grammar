// The grammar end to end: every document under example/ and tests/ parses
// clean (recovered() false, no diagnostics, the right root type), and a few
// real field values come back out of several documents' ASTs.

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "iri/ast.hpp"
#include "iri/generated/Iri/Module.hpp"

namespace {

namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      iri::generated::Iri::createParser();
  return *p;
}

// Every document by name, so a readback check can find the one it wants
// without re-reading the file. `text` outlives `result`: every string_view
// in the tree is a slice of it.
struct Doc {
  fs::path path;
  std::string text;
  cursiv::ParseResult result;
};

const iri::ast::Iri* iri_of(const cursiv::ParseResult& r) {
  return r.valueAs<iri::ast::Iri>();
}

void the_examples_parse() {
  std::vector<fs::path> paths;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".iri")
        paths.push_back(entry.path());
  REQUIRE(!paths.empty());

  // `reserve` up front, then parse `text` only once it sits at its final,
  // stable address: a short document fits `std::string`'s inline buffer, so
  // parsing before the move/copy into place leaves every string_view
  // dangling the moment the temporary is gone.
  std::vector<Doc> docs;
  docs.reserve(paths.size());
  for (const fs::path& path : paths) {
    docs.push_back(Doc{path, cursiv::test::readFile(path.string()), {}});
    Doc& doc = docs.back();
    CHECK(!doc.text.empty());
    doc.result = cursiv::test::expectCleanParse(engine(), doc.text,
                                                path.filename().string());
    REQUIRE(iri_of(doc.result) != nullptr);
  }

  const auto find = [&](std::string_view name) -> const Doc* {
    for (const Doc& d : docs)
      if (d.path.filename() == name) return &d;
    return nullptr;
  };

  // example1.iri: the fragment marker `#` is not a path character, so a
  // character reference like "&#xFC;" splits into a path and a fragment
  // rather than reading as one opaque run.
  if (const Doc* d = find("example1.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.scheme == "http");
    REQUIRE(iri.authority != nullptr);
    CHECK(iri.authority->raw == "www.example.org");
    CHECK(iri.path == "/D&");
    REQUIRE(iri.has_fragment);
    CHECK(iri.fragment == "xFC;rst");
    REQUIRE(!iri.has_query);
  } else {
    CHECK(!"example1.iri not found");
    return;
  }

  // example2.iri: a percent-encoded octet is one path character, not three.
  if (const Doc* d = find("example2.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.path == "/D%FCrst");
    REQUIRE(!iri.has_fragment);
    REQUIRE(!iri.has_query);
  } else {
    CHECK(!"example2.iri not found");
    return;
  }

  if (const Doc* d = find("ipv6.iri")) {
    const auto& iri = *iri_of(d->result);
    REQUIRE(iri.authority != nullptr);
    CHECK(iri.authority->raw == "[2001:db8::1]");
    CHECK(iri.path == "/path");
  } else {
    CHECK(!"ipv6.iri not found");
    return;
  }

  if (const Doc* d = find("userinfo_port.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.scheme == "ftp");
    REQUIRE(iri.authority != nullptr);
    CHECK(iri.authority->raw == "user:pass@host.example.org:2121");
    CHECK(iri.path == "/path");
  } else {
    CHECK(!"userinfo_port.iri not found");
    return;
  }

  // An empty authority ("//" with nothing before the next "/") is still an
  // authority: `Authority::raw` is empty, but the node exists.
  if (const Doc* d = find("empty_authority.iri")) {
    const auto& iri = *iri_of(d->result);
    REQUIRE(iri.authority != nullptr);
    CHECK(iri.authority->raw.empty());
    CHECK(iri.path == "/etc/passwd");
  } else {
    CHECK(!"empty_authority.iri not found");
    return;
  }

  // No "//" at all: no authority node, and the colon inside the path is
  // ordinary path text (ipchar admits ':').
  if (const Doc* d = find("rootless_urn.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.scheme == "urn");
    REQUIRE(iri.authority == nullptr);
    CHECK(iri.path == "isbn:0-486-27557-4");
  } else {
    CHECK(!"rootless_urn.iri not found");
    return;
  }

  if (const Doc* d = find("empty_hier.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.scheme == "a");
    REQUIRE(iri.authority == nullptr);
    CHECK(iri.path.empty());
    REQUIRE(!iri.has_query);
    REQUIRE(!iri.has_fragment);
  } else {
    CHECK(!"empty_hier.iri not found");
    return;
  }

  if (const Doc* d = find("query_fragment.iri")) {
    const auto& iri = *iri_of(d->result);
    REQUIRE(iri.has_query);
    CHECK(iri.query == "a=1&b=2");
    REQUIRE(iri.has_fragment);
    CHECK(iri.fragment == "frag");
  } else {
    CHECK(!"query_fragment.iri not found");
    return;
  }

  if (const Doc* d = find("ucschar.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.path == "/caf\xc3\xa9");
  } else {
    CHECK(!"ucschar.iri not found");
    return;
  }

  if (const Doc* d = find("dec_octet_ipv4.iri")) {
    const auto& iri = *iri_of(d->result);
    REQUIRE(iri.authority != nullptr);
    CHECK(iri.authority->raw == "192.168.1.1");
  } else {
    CHECK(!"dec_octet_ipv4.iri not found");
    return;
  }

  if (const Doc* d = find("pct_encoded.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.path == "/a%20b");
    REQUIRE(iri.has_query);
    CHECK(iri.query == "x=%2F");
  } else {
    CHECK(!"pct_encoded.iri not found");
    return;
  }

  // A leading "//" past the authority is ordinary path text: the guard that
  // keeps the no-authority path terminal from swallowing the "//" marker
  // does not reach here, since the authority is already behind us.
  if (const Doc* d = find("double_slash_path.iri")) {
    const auto& iri = *iri_of(d->result);
    CHECK(iri.path == "//a/b");
  } else {
    CHECK(!"double_slash_path.iri not found");
    return;
  }

  // Two documents this port's own grammar must refuse: a raw space is no
  // IRI character at all, and an empty document has no scheme to open on.
  for (const std::string_view text :
       {std::string_view("http://x/a b"), std::string_view("")}) {
    const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  audit_regressions::run();
  return cursiv::test::report("iri_grammar_test");
}
