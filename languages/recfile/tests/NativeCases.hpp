#pragma once
#include <string_view>
struct NativeCase {
  std::string_view name, file, native, error;
};
inline constexpr NativeCase nativeCases[]{
    {"ordinary", "ordinary.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"},{\"kind\":"
     "\"field\",\"name\":\"Age\",\"value\":\"37\"}],\"kind\":\"record\"},{"
     "\"entries\":[{\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Bob\"}],"
     "\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"punctuation", "punctuation.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"URL\",\"value\":\"https://x.test/"
     "a?b=1#frag\"},{\"kind\":\"field\",\"name\":\"Path\",\"value\":\"/a/"
     "[b](c)!@#$%^&*\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"empty-value", "empty-value.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Empty\",\"value\":\"\"},{\"kind\":"
     "\"field\",\"name\":\"Other\",\"value\":\"X\"}],\"kind\":\"record\"}],"
     "\"type\":null}]",
     ""},
    {"empty-final", "empty-final.rec", "", "recfile.empty-eof"},
    {"empty-padded-final", "empty-padded-final.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Empty\",\"value\":\"\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"no-final-newline", "no-final-newline.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"double-space", "double-space.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\" "
     "Ada\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"tab-padding", "tab-padding.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"\\tAda\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"continuation", "continuation.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":"
     "\"first\\nsecond\\nthird\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"empty-continuation", "empty-continuation.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"\\nfirst\\n\\nlast\"}],"
     "\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"double-space-continuation", "double-space-continuation.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"first\\n "
     "second\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"splice", "splice.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"abcdef\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"splice-indent", "splice-indent.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"abc  "
     "def\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"mixed-continuation", "mixed-continuation.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"abc\\ndef\\ngh\"}],"
     "\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"literal-backslash", "literal-backslash.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"a\\\\b\\\\n\"}],"
     "\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"trailing-backslash", "trailing-backslash.rec", "",
     "recfile.continuation"},
    {"unicode", "unicode.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Élodie\"},{\"kind\":"
     "\"field\",\"name\":\"Text\",\"value\":\"中文\"}],\"kind\":\"record\"}],"
     "\"type\":null}]",
     ""},
    {"comments", "comments.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"kind\":"
     "\"comment\",\"text\":\" before# "
     "second\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Name\",\"value\":"
     "\"Ada\"},{\"kind\":\"comment\",\"text\":\" "
     "after\"},{\"kind\":\"field\",\"name\":\"Age\",\"value\":\"37\"}],"
     "\"kind\":\"record\"},{\"kind\":\"comment\",\"text\":\" "
     "between\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Name\",\"value\":"
     "\"Bob\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"comment-only", "comment-only.rec", "[]", ""},
    {"blank-separator", "blank-separator.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"}],\"kind\":"
     "\"record\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Name\","
     "\"value\":\"Bob\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"leading-indent", "leading-indent.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"inner-indent", "inner-indent.rec", "", "recfile.indentation"},
    {"empty", "empty.rec", "[]", ""},
    {"leading-blanks", "leading-blanks.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"descriptors", "descriptors.rec",
     "[{\"descriptor\":[{\"kind\":\"field\",\"name\":\"%rec\",\"value\":"
     "\"Person\"},{\"kind\":\"field\",\"name\":\"%type\",\"value\":\"Age "
     "int\"},{\"kind\":\"field\",\"name\":\"%doc\",\"value\":\"\\npeople\"}],"
     "\"descriptor_pos\":0,\"items\":[{\"entries\":[{\"kind\":\"field\","
     "\"name\":\"Name\",\"value\":\"Ada\"},{\"kind\":\"field\",\"name\":"
     "\"Age\",\"value\":\"37\"}],\"kind\":\"record\"}],\"type\":\"Person\"},{"
     "\"descriptor\":[{\"kind\":\"field\",\"name\":\"%rec\",\"value\":"
     "\"Place\"}],\"descriptor_pos\":0,\"items\":[{\"entries\":[{\"kind\":"
     "\"field\",\"name\":\"Name\",\"value\":\"Paris\"}],\"kind\":\"record\"}],"
     "\"type\":\"Place\"}]",
     ""},
    {"untyped-before", "untyped-before.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Generic\"}],\"kind\":"
     "\"record\"}],\"type\":null},{\"descriptor\":[{\"kind\":\"field\","
     "\"name\":\"%rec\",\"value\":\"Person\"}],\"descriptor_pos\":0,\"items\":["
     "{\"entries\":[{\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"}],"
     "\"kind\":\"record\"}],\"type\":\"Person\"}]",
     ""},
    {"descriptor-without-rec", "descriptor-without-rec.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"%type\",\"value\":\"Age "
     "int\"}],\"kind\":\"record\"},{\"entries\":[{\"kind\":\"field\",\"name\":"
     "\"Name\",\"value\":\"Ada\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"duplicate-fields", "duplicate-fields.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"},{\"kind\":"
     "\"field\",\"name\":\"Name\",\"value\":\"A\"}],\"kind\":\"record\"}],"
     "\"type\":null}]",
     ""},
    {"bad-name", "bad-name.rec", "", "recfile.name"},
    {"digit-name", "digit-name.rec", "", "recfile.name"},
    {"missing-colon", "missing-colon.rec", "", "recfile.line"},
    {"crlf", "crlf.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\\r\"},{\"kind\":"
     "\"field\",\"name\":\"Age\",\"value\":\"37\\r\"}],\"kind\":\"record\"}],"
     "\"type\":null}]",
     ""},
    {"cr-only", "cr-only.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\\rAge: "
     "37\\r\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"continuation-eof", "continuation-eof.rec", "", "recfile.continuation"},
    {"empty-splice", "empty-splice.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"plus-after-splice", "plus-after-splice.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"a+b\"}],\"kind\":"
     "\"record\"}],\"type\":null}]",
     ""},
    {"example-example1", "example-example1.rec",
     "[{\"descriptor\":[{\"kind\":\"field\",\"name\":\"%rec\",\"value\":"
     "\"Texts\"},{\"kind\":\"field\",\"name\":\"%type\",\"value\":\"Year "
     "int\"}],\"descriptor_pos\":1,\"items\":[{\"kind\":\"comment\",\"text\":"
     "\" This is a recfile "
     "document.\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Author\","
     "\"value\":\"Doug "
     "McIlroy\"},{\"kind\":\"field\",\"name\":\"Year\",\"value\":\"1964\"},{"
     "\"kind\":\"field\",\"name\":\"Note\",\"value\":\"The Origin of Unix "
     "Pipes\"}],\"kind\":\"record\"},{\"entries\":[{\"kind\":\"field\","
     "\"name\":\"Title\",\"value\":\"Unix Text "
     "Processing\"},{\"kind\":\"field\",\"name\":\"Author\",\"value\":\"Dale "
     "Dougherty\"},{\"kind\":\"field\",\"name\":\"Author\",\"value\":\"Tim "
     "O'Reilly\"},{\"kind\":\"field\",\"name\":\"Year\",\"value\":\"1987\"},{"
     "\"kind\":\"field\",\"name\":\"Publisher\",\"value\":\"Hayden "
     "Books\"}],\"kind\":\"record\"},{\"entries\":[{\"kind\":\"field\","
     "\"name\":\"Author\",\"value\":\"William "
     "Shakespeare\"},{\"kind\":\"field\",\"name\":\"Title\",\"value\":"
     "\"Hamlet\"},{\"kind\":\"field\",\"name\":\"Year\",\"value\":\"1599\"},{"
     "\"kind\":\"field\",\"name\":\"Year\",\"value\":\"1600\"},{\"kind\":"
     "\"field\",\"name\":\"Year\",\"value\":\"1601\"}],\"kind\":\"record\"}],"
     "\"type\":\"Texts\"}]",
     ""},
    {"example-example2", "example-example2.rec",
     "[{\"descriptor\":[{\"kind\":\"field\",\"name\":\"%rec\",\"value\":"
     "\"Book\"},{\"kind\":\"field\",\"name\":\"%mandatory\",\"value\":"
     "\"Title\"},{\"kind\":\"field\",\"name\":\"%type\",\"value\":\"Location "
     "enum loaned home "
     "unknown\"},{\"kind\":\"field\",\"name\":\"%doc\",\"value\":\"\\nA book "
     "in my personal "
     "collection.\"}],\"descriptor_pos\":1,\"items\":[{\"kind\":\"comment\","
     "\"text\":\" -*- mode: rec "
     "-*-\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Title\",\"value\":"
     "\"GNU Emacs "
     "Manual\"},{\"kind\":\"field\",\"name\":\"Author\",\"value\":\"Richard M. "
     "Stallman\"},{\"kind\":\"field\",\"name\":\"Publisher\",\"value\":\"FSF\"}"
     ",{\"kind\":\"field\",\"name\":\"Location\",\"value\":\"home\"}],\"kind\":"
     "\"record\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Title\","
     "\"value\":\"The Colour of "
     "Magic\"},{\"kind\":\"field\",\"name\":\"Author\",\"value\":\"Terry "
     "Pratchett\"},{\"kind\":\"field\",\"name\":\"Location\",\"value\":"
     "\"loaned\"}],\"kind\":\"record\"},{\"entries\":[{\"kind\":\"field\","
     "\"name\":\"Title\",\"value\":\"Mio "
     "Cid\"},{\"kind\":\"field\",\"name\":\"Author\",\"value\":\"Anonymous\"},{"
     "\"kind\":\"field\",\"name\":\"Location\",\"value\":\"home\"}],\"kind\":"
     "\"record\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Title\","
     "\"value\":\"chapters.gnu.org administration "
     "guide\"},{\"kind\":\"field\",\"name\":\"Author\",\"value\":\"Nacho "
     "Gonzalez\"},{\"kind\":\"field\",\"name\":\"Author\",\"value\":\"Jose E. "
     "Marchesi\"},{\"kind\":\"field\",\"name\":\"Location\",\"value\":"
     "\"unknown\"}],\"kind\":\"record\"},{\"entries\":[{\"kind\":\"field\","
     "\"name\":\"Title\",\"value\":\"Yeelong User "
     "Manual\"},{\"kind\":\"field\",\"name\":\"Location\",\"value\":\"home\"}],"
     "\"kind\":\"record\"},{\"kind\":\"comment\",\"text\":\" End of "
     "books.rec\"}],\"type\":\"Book\"}]",
     ""},
    {"no-padding", "no-padding.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Name\",\"value\":\"Ada\"},{\"kind\":"
     "\"field\",\"name\":\"Age\",\"value\":\"37\"}],\"kind\":\"record\"}],"
     "\"type\":null}]",
     ""},
    {"tab-continuation", "tab-continuation.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"entries\":[{"
     "\"kind\":\"field\",\"name\":\"Text\",\"value\":\"first\\n\\tsecond\"}],"
     "\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"leading-comment-indent", "leading-comment-indent.rec",
     "[{\"descriptor\":null,\"descriptor_pos\":0,\"items\":[{\"kind\":"
     "\"comment\",\"text\":\" "
     "first\"},{\"entries\":[{\"kind\":\"field\",\"name\":\"Name\",\"value\":"
     "\"Ada\"}],\"kind\":\"record\"}],\"type\":null}]",
     ""},
    {"inner-comment-indent", "inner-comment-indent.rec", "",
     "recfile.indentation"}};
