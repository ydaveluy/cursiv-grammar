#pragma once

#include <cmath>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "wkt/CoreServices.hpp"
#include "wkt/Numbers.hpp"

inline void native_regressions() {
  namespace ast = wkt::ast;
  auto language =
      cursiv::createLanguage<wkt::WktCoreServices, wkt::WktSharedCoreServices,
                             wkt::install_core_module>();
  const auto clean = [](const auto& r) {
    return r.accepted && !r.cst().recovered() && r.diagnostics.empty() &&
           r.value;
  };
  for (const std::string type :
       {"POINT", "LINESTRING", "LINEARRING", "POLYGON", "MULTIPOINT",
        "MULTILINESTRING", "MULTIPOLYGON", "GEOMETRYCOLLECTION",
        "CIRCULARSTRING", "COMPOUNDCURVE", "CURVEPOLYGON", "MULTICURVE",
        "MULTISURFACE"}) {
    for (const auto& [suffix, dim] :
         std::vector<std::pair<std::string, ast::Dim>>{{"", ast::Dim::none},
                                                       {"Z", ast::Dim::z},
                                                       {"M", ast::Dim::m},
                                                       {"ZM", ast::Dim::zm}}) {
      const auto source = type + suffix + " EMPTY";
      const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
      REQUIRE(clean(r));
      const auto* doc = cursiv::ast_cast<ast::Document>(r.value);
      REQUIRE(doc);
      REQUIRE(doc->geometries.size() == 1);
      CHECK(doc->geometries[0]->dim == dim);
      CHECK(doc->geometries[0]->parent == doc);
    }
  }
  const auto r = language.language.parser->parse(
      "POINTZM(1e999 -1e-999 0x1p+3 +.25)", cursiv::kNoCancel);
  REQUIRE(clean(r));
  const auto* g = cursiv::ast_cast<ast::PointGeom>(
      cursiv::ast_cast<ast::Document>(r.value)->geometries[0]);
  REQUIRE(g);
  REQUIRE(g->value);
  REQUIRE(g->value->ordinates.size() == 4);
  CHECK(g->value->ordinates[0] == "1e999");
  CHECK(g->value->ordinates[1] == "-1e-999");
  CHECK(g->value->ordinates[2] == "0x1p+3");
  CHECK(g->value->ordinates[3] == "+.25");
  CHECK(*wkt::ordinate_value(g->value->ordinates[0]) == INFINITY);
  REQUIRE(std::signbit(*wkt::ordinate_value(g->value->ordinates[1])));
  CHECK(*wkt::ordinate_value(g->value->ordinates[2]) == 8);
  CHECK(*wkt::ordinate_value(g->value->ordinates[3]) == .25);
  const auto typed = language.language.parser->parse(
      "COMPOUNDCURVE(LINESTRING(0 0,1 1),CIRCULARSTRING(1 1,2 2,3 1))",
      cursiv::kNoCancel);
  REQUIRE(clean(typed));
  const auto* compound = cursiv::ast_cast<ast::CompoundCurveGeom>(
      cursiv::ast_cast<ast::Document>(typed.value)->geometries[0]);
  REQUIRE(compound);
  REQUIRE(compound->members.size() == 2);
  const auto* first = std::get_if<ast::Geometry*>(&compound->members[0]);
  REQUIRE(first);
  REQUIRE(cursiv::ast_cast<ast::LineStringGeom>(*first));
  CHECK((*first)->parent == compound);
  for (const std::string source :
       {"POINT (Infinity -Infinity)", "LINESTRING(+NaN -NaN,0x1p2 1e999)",
        "LINEARRING(0 0,1 1,0 0)", "CIRCULARSTRING(0 0)",
        "CIRCULARSTRING(0 0,1 1,2 2,3 3)",
        "MULTISURFACE(POLYGON((0 0,1 0,1 1,0 0)),EMPTY)"}) {
    const auto p = language.language.parser->parse(source, cursiv::kNoCancel);
    REQUIRE(clean(p));
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  struct Invalid {
    std::string source;
    std::string code;
  };
  for (const auto& c : std::vector<Invalid>{
           {"POINT(1)", "wkt.coordinate-arity"},
           {"POINT(1 2 3 4 5)", "wkt.coordinate-arity"},
           {"POINT()", "wkt.coordinate-arity"},
           {"POINT(1-2 3)", "wkt.ordinate"},
           {"POINT(1e 2)", "wkt.ordinate"},
           {"POINT Z(1 2)", "wkt.dimension"},
           {"LINESTRING(0 0,1 1 2)", "wkt.dimension"},
           {"LINESTRING(1 2)", "wkt.line-size"},
           {"POLYGON((0 0,1 0,1 1))", "wkt.ring-closure"},
           {"LINEARRING(0 0,0 0)", "wkt.ring-size"},
           {"CIRCULARSTRING(0 0,1 1)", "wkt.circular-size"},
           {"GEOMETRYCOLLECTION M(POINTZ(1 2 3))", "wkt.child-dimension"},
           {"COMPOUNDCURVE(EMPTY)", "wkt.empty-curve-section"},
           {"COMPOUNDCURVE((0 0,1 1),(2 2,3 3))", "wkt.curve-continuity"},
           {"POLYGON(EMPTY,(0 0,1 0,1 1,0 0))", "wkt.empty-shell"}}) {
    const auto p = language.language.parser->parse(c.source, cursiv::kNoCancel);
    REQUIRE(clean(p));
    const auto v = cursiv::test::validationHelper(language.language, c.source);
    REQUIRE(v.diagnostics.size() == 1);
    REQUIRE(v.diagnostics[0].code);
    CHECK(v.diagnostics[0].code->string() == c.code);
  }
  const auto location =
      cursiv::test::validationHelper(language.language, "POINT(1e 2)");
  REQUIRE(location.diagnostics.size() == 1);
  CHECK(location.diagnostics[0].range.begin == 6);
  CHECK(location.diagnostics[0].range.end == 8);
}
