#pragma once
#include <string_view>
struct NativeCase {
  std::string_view file, name, nativeFont, error;
  bool native;
};
inline constexpr NativeCase nativeCases[] = {
    {"ordinary.bdf", "ordinary",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"glyph-punctuation.bdf", "glyph-punctuation",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"415f623a31\",\"swidth\":"
     "960}],\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"glyph-spaces.bdf", "glyph-spaces",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"4361706974616c2041\","
     "\"swidth\":960}],\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,"
     "\"name\":\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,"
     "\"name\":\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,"
     "\"name\":\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,"
     "75,75],\"unencoded\":[]}",
     "", true},
    {"font-punctuation.bdf", "font-punctuation",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f5f6e616d653a76617269616e74\",\"properties\":[{"
     "\"kind\":2,\"name\":\"464f4e545f415343454e54\",\"value\":\"2\"},{"
     "\"kind\":2,\"name\":\"464f4e545f44455343454e54\",\"value\":\"0\"},{"
     "\"kind\":1,\"name\":\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],"
     "\"size\":[8,75,75],\"unencoded\":[]}",
     "", true},
    {"property-punctuation.bdf", "property-punctuation",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"},{\"kind\":1,\"name\":"
     "\"435553544f4d2d50524f50\",\"value\":\"76616c7565\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"atom-spaces.bdf", "atom-spaces",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":"
     "\"756e71756f7465642066616d696c79206e616d65\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"atom-quotes.bdf", "atom-quotes",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"61222262\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"secondary-encoding.bdf", "secondary-encoding",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"bpp2.bdf", "bpp2",
     "{\"bbx\":[8,2,0,0],\"bpp\":2,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"80804040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}"
     "],\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"bpp4.bdf", "bpp4",
     "{\"bbx\":[8,2,0,0],\"bpp\":4,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"123456789abcdef0\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\","
     "\"swidth\":960}],\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,"
     "\"name\":\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,"
     "\"name\":\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,"
     "\"name\":\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,"
     "75,75],\"unencoded\":[]}",
     "", true},
    {"header-order.bdf", "header-order",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"glyph-order.bdf", "glyph-order",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"hash-comment.bdf", "hash-comment",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"zero-height.bdf", "zero-height",
     "{\"bbx\":[8,0,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,0,0,0],\"bitmap\":"
     "\"\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"0\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"chars-mismatch.bdf", "chars-mismatch",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "bdf.character-count", true},
    {"properties-overflow.bdf", "properties-overflow", "", "bdf.property-count",
     false},
    {"short-bitmap.bdf", "short-bitmap", "", "bdf.bitmap-height", false},
    {"wide-nine.bdf", "wide-nine",
     "{\"bbx\":[9,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[9,2,0,0],\"bitmap\":"
     "\"80804040\",\"dwidth\":9,\"encoding\":65,\"name\":\"41\",\"swidth\":"
     "1080}],\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "", true},
    {"short-row.bdf", "short-row",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "bdf.bitmap-width", true},
    {"long-row.bdf", "long-row",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"8040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "bdf.bitmap-width", true},
    {"nonhex-row.bdf", "nonhex-row",
     "{\"bbx\":[8,2,0,0],\"bpp\":1,\"glyphs\":[{\"bbx\":[8,2,0,0],\"bitmap\":"
     "\"0040\",\"dwidth\":8,\"encoding\":65,\"name\":\"41\",\"swidth\":960}],"
     "\"name\":\"64656d6f\",\"properties\":[{\"kind\":2,\"name\":"
     "\"464f4e545f415343454e54\",\"value\":\"2\"},{\"kind\":2,\"name\":"
     "\"464f4e545f44455343454e54\",\"value\":\"0\"},{\"kind\":1,\"name\":"
     "\"46414d494c595f4e414d45\",\"value\":\"44656d6f\"}],\"size\":[8,75,75],"
     "\"unencoded\":[]}",
     "bdf.bitmap-digits", true},
};
