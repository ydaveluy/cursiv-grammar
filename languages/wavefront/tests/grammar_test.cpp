#include "audit_regressions.hpp"
#include "code_audit.hpp"
// The smoke test of the language: every corpus document parses clean, and a
// few are read back field by field to catch a converter that silently
// mismaps its value.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "wavefront/CoreServices.hpp"
#include "wavefront/ast.hpp"

namespace {

const char* const kExamples[] = {
    ("b1_14_bezier_in_u_direction_with_b_spline_in_v_direction_with_basis_"
     "matrix.obj"),
    "b1_14_cubic_bezier_surface_with_basis_matrix.obj",
    "b1_14_hermite_curve_with_basis_matrix.obj",
    "b1_20_cube.obj",
    "b1_20_square.obj",
    "b1_21_cube_with_negative_reference_numbers.obj",
    "b1_27_taylor_curve.obj",
    "b1_28_bezier_curve.obj",
    "b1_29_b_spline_surface.obj",
    "b1_30_cardinal_surface.obj",
    "b1_31_rational_b_spline_surface.obj",
    "b1_32_trimmed_nurb_surface.obj",
    "b1_33_two_trimming_regions_with_hole.obj",
    "b1_35_trimming_with_special_curve.obj",
    "b1_36_trimming_with_special_points.obj",
    "b1_39_connectivity_between_two_surfaces.obj",
    "b1_43_cube_with_group_names.obj",
    "b1_44_two_adjoining_squares_with_smoothing_group.obj",
    "b1_45_two_adjoining_squares_with_vertex_normals.obj",
    "b1_46_merging_group.obj",
    "b1_55_cube_with_materials.obj",
    "b1_56_cube_casting_shadow.obj",
    "b1_57_cube_casting_reflection.obj",
    "b1_58_texture_mapped_square.obj",
    "b1_59_approximation_technique_for_surface.obj",
    "b1_60_approximation_technique_for_curve.obj",
    "b1_76_cardinal_curve.obj",
    "b1_77_bezier_patch.obj",
    "b1_76_cardinal_curve_old.obj",
    "b1_77_bezier_patch_old.obj",
    "usemtl-issue-68.obj",
};

using Language =
    decltype(cursiv::createLanguage<wavefront::WavefrontCoreServices,
                                    wavefront::WavefrontSharedCoreServices,
                                    wavefront::install_core_module>());

cursiv::ParseResult parse_clean(const Language& language,
                                const std::string& path,
                                const std::string& text) {
  cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text, path);
  CHECK(result.valueAs<wavefront::ast::Document>() != nullptr);
  return result;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<wavefront::WavefrontCoreServices,
                             wavefront::WavefrontSharedCoreServices,
                             wavefront::install_core_module>();

  for (const char* source :
       {"cstype bezier rat\n", "cstype rat bezier rat\n"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    parse_clean(language, name, text);
  }

  // features.obj covers what the corpus never uses: points, lines, object
  // name, the display toggles, level of detail, maplib/usemap, "off"
  // smoothing/merging groups, call/csh, and the ctech/stech forms the
  // corpus leaves untried.
  {
    const std::string path = std::string(CURSIV_TEST_DIR) + "/features.obj";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    const auto parsed = parse_clean(language, "features.obj", text);
    const auto* doc = parsed.valueAs<wavefront::ast::Document>();
    REQUIRE(doc != nullptr);

    const wavefront::ast::Statement* objectName = nullptr;
    const wavefront::ast::Statement* points = nullptr;
    const wavefront::ast::Statement* call = nullptr;
    const wavefront::ast::Statement* csh = nullptr;
    const wavefront::ast::Statement* useMapName = nullptr;
    const wavefront::ast::Statement* useMapOff = nullptr;
    for (const wavefront::ast::Statement* const stmt : doc->statements) {
      if (stmt->type == &cursiv::kAstTypeTag<wavefront::ast::ObjectName>)
        objectName = stmt;
      else if (stmt->type == &cursiv::kAstTypeTag<wavefront::ast::Points>)
        points = stmt;
      else if (stmt->type == &cursiv::kAstTypeTag<wavefront::ast::Call>)
        call = stmt;
      else if (stmt->type == &cursiv::kAstTypeTag<wavefront::ast::Csh>)
        csh = stmt;
      else if (stmt->type == &cursiv::kAstTypeTag<wavefront::ast::UseMap>) {
        const auto& um = *static_cast<const wavefront::ast::UseMap*>(stmt);
        (um.off ? useMapOff : useMapName) = stmt;
      }
    }

    REQUIRE(objectName != nullptr);
    CHECK(static_cast<const wavefront::ast::ObjectName*>(objectName)->name ==
          "widget");

    REQUIRE(points != nullptr);
    const auto& p = *static_cast<const wavefront::ast::Points*>(points);
    REQUIRE(p.v.size() == 3);
    CHECK(p.v[0]->vertex == "1");
    CHECK(p.v[1]->vertex == "2");
    CHECK(p.v[2]->vertex == "3");

    REQUIRE(call != nullptr);
    const auto& c = *static_cast<const wavefront::ast::Call*>(call);
    CHECK(c.filename == "other.obj");
    REQUIRE(c.args.size() == 2);
    CHECK(c.args[0] == "arg1");
    CHECK(c.args[1] == "arg2");

    REQUIRE(csh != nullptr);
    const auto& sh = *static_cast<const wavefront::ast::Csh*>(csh);
    CHECK(sh.command == "backup");
    REQUIRE(sh.dash);
    REQUIRE(sh.args.size() == 1);
    CHECK(sh.args[0] == "nightly");

    REQUIRE(useMapName != nullptr);
    REQUIRE(useMapOff != nullptr);
    const auto& umName =
        *static_cast<const wavefront::ast::UseMap*>(useMapName);
    REQUIRE(umName.name.has_value());
    CHECK(*umName.name == "tiles");
  }

  // b1_20_cube.obj, read back field by field: 8 vertices then 6 faces, no
  // texture/normal indices.
  {
    const std::string path =
        std::string(CURSIV_EXAMPLE_DIR) + "/b1_20_cube.obj";
    const std::string text = cursiv::test::readFile(path);
    const auto parsed = parse_clean(language, "b1_20_cube.obj", text);
    const auto* doc = parsed.valueAs<wavefront::ast::Document>();
    REQUIRE(doc != nullptr);
    REQUIRE(doc->statements.size() == 14);

    REQUIRE(doc->statements[0]->type ==
            &cursiv::kAstTypeTag<wavefront::ast::Vertex>);
    const auto& v0 =
        *static_cast<const wavefront::ast::Vertex*>(doc->statements[0]);
    CHECK(v0.x == 0.0);
    CHECK(v0.y == 2.0);
    CHECK(v0.z == 2.0);
    REQUIRE(!v0.w.has_value());

    REQUIRE(doc->statements[8]->type ==
            &cursiv::kAstTypeTag<wavefront::ast::Faces>);
    const auto& f0 =
        *static_cast<const wavefront::ast::Faces*>(doc->statements[8]);
    REQUIRE(f0.v.size() == 4);
    const auto* const first = f0.v[0];
    REQUIRE(first != nullptr);
    CHECK(first->vertex == "1");
  }

  // b1_43_cube_with_group_names.obj: group names, read back as text.
  {
    const std::string path =
        std::string(CURSIV_EXAMPLE_DIR) + "/b1_43_cube_with_group_names.obj";
    const std::string text = cursiv::test::readFile(path);
    const auto parsed =
        parse_clean(language, "b1_43_cube_with_group_names.obj", text);
    const auto* doc = parsed.valueAs<wavefront::ast::Document>();
    REQUIRE(doc != nullptr);
    REQUIRE(doc->statements.size() == 20);
    REQUIRE(doc->statements[8]->type ==
            &cursiv::kAstTypeTag<wavefront::ast::Group>);
    const auto& g =
        *static_cast<const wavefront::ast::Group*>(doc->statements[8]);
    REQUIRE(g.names.size() == 2);
    CHECK(g.names[0] == "front");
    CHECK(g.names[1] == "cube");
  }

  // b1_31_rational_b_spline_surface.obj: `cstype rat bspline`, and a
  // vertex with an explicit `w` beside one that defaults it.
  {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) +
                             "/b1_31_rational_b_spline_surface.obj";
    const std::string text = cursiv::test::readFile(path);
    const auto parsed =
        parse_clean(language, "b1_31_rational_b_spline_surface.obj", text);
    const auto* doc = parsed.valueAs<wavefront::ast::Document>();
    REQUIRE(doc != nullptr);

    const auto& v1 =
        *static_cast<const wavefront::ast::Vertex*>(doc->statements[1]);
    REQUIRE(v1.w.has_value());
    CHECK(*v1.w == 7.6);

    const wavefront::ast::CurveSurfaceType* cstype = nullptr;
    for (const wavefront::ast::Statement* const stmt : doc->statements)
      if (stmt->type == &cursiv::kAstTypeTag<wavefront::ast::CurveSurfaceType>)
        cstype = static_cast<const wavefront::ast::CurveSurfaceType*>(stmt);
    REQUIRE(cstype != nullptr);
    REQUIRE(cstype->rational);
    CHECK(cstype->kind == wavefront::ast::CurveSurfaceKind::bspline);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("wavefront_grammar_test");
}
