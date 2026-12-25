#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "tcpheader/CoreServices.hpp"
#include "tcpheader/ast.hpp"
#include "tcpheader/generated/Tcpheader/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = tcpheader::generated::Tcpheader::createParser();

  namespace ast = tcpheader::ast;

  std::string text(20, '\0');
  text[0] = ' ';
  text[1] = ' ';
  text[8] = '\t';
  text[9] = '\n';
  auto r = cursiv::test::expectCleanParse(*parser, text);

  auto* d = as<ast::SegmentHeader>(r.value);
  CHECK(d && d->sourcePort == "  " && d->sequenceNumber.size() == 4 &&
        d->ackNumber.size() == 4 && d->ackNumber[0] == '\t' &&
        d->ackNumber[1] == '\n');

  const auto language =
      cursiv::createLanguage<tcpheader::TcpheaderCoreServices,
                             tcpheader::TcpheaderSharedCoreServices,
                             tcpheader::install_core_module>();
  for (unsigned words : {5, 6, 8, 15}) {
    std::string header(4 * words, '\0');
    header[12] = static_cast<char>(words << 4);
    for (std::size_t i = 20; i < header.size(); ++i)
      header[i] = static_cast<char>(i * 71);
    const auto parsed = cursiv::test::expectCleanParse(*parser, header);
    const auto* value = parsed.valueAs<ast::SegmentHeader>();
    CHECK(value && value->options == std::string_view(header).substr(20));
    CHECK(cursiv::test::validationHelper(language.language, header)
              .diagnostics.empty());
  }
  for (unsigned words : {0, 4, 6, 15}) {
    std::string header(20, '\0');
    header[12] = static_cast<char>(words << 4);
    cursiv::test::expectCleanParse(*parser, header);

    const auto validation =
        cursiv::test::validationHelper(language.language, header);
    CHECK(validation.diagnostics.size() == 1 &&
          validation.diagnostics[0].code &&
          validation.diagnostics[0].code->isString() &&
          validation.diagnostics[0].code->string() == "tcpheader.length" &&
          validation.diagnostics[0].range.begin == 12 &&
          validation.diagnostics[0].range.end == 14);
  }
}
}  // namespace audit_regressions
