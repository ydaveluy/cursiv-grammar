#pragma once
struct Case {
  const char* name;
  const char* source;
  bool clean;
  const char* expected;
  const char* errors;
};
inline constexpr Case cases[] = {
    {"original-BlockTagsExample",
     "/**\n * A description text.\n * \n * @see A first block tag\n * @see A "
     "second block tag\n *      with multiple lines\n */",
     true,
     "{\"description\":[{\"text\":\"\\n *\"},{\"text\":\" \"},{\"text\":\"A "
     "description text.\"},{\"text\":\"\\n *\"},{\"text\":\" "
     "\"},{\"text\":\"\\n *\"}],\"tags\":[{\"content\":[{\"text\":\" A first "
     "block tag\"},{\"text\":\"\\n "
     "*\"}],\"name\":\"see\"},{\"content\":[{\"text\":\" A second block "
     "tag\"},{\"text\":\"\\n *\"},{\"text\":\"      \"},{\"text\":\"with "
     "multiple lines\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"see\"}],\"wrapped\":true}",
     ""},
    {"original-SimpleExample", "/**\n * A description text.\n */", true,
     "{\"description\":[{\"text\":\"\\n *\"},{\"text\":\" \"},{\"text\":\"A "
     "description text.\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"original-Empty", "", true,
     "{\"description\":[],\"tags\":[],\"wrapped\":false}", ""},
    {"original-InlineTags",
     "/**\n * Computes the checksum of {@code data} using {@link "
     "Hasher#digest(byte[])}.\n * A nested brace expression is legal: {@code "
     "int[] xs = {1, 2, 3};}.\n *\n * @param data the bytes to hash\n * "
     "@return the checksum, or {@code -1} if {@code data} is empty\n * @see "
     "Hasher\n */",
     true,
     "{\"description\":[{\"text\":\"\\n *\"},{\"text\":\" "
     "\"},{\"text\":\"Computes the checksum of \"},{\"content\":\" "
     "data\",\"name\":\"code\",\"value\":\"data\"},{\"text\":\" using "
     "\"},{\"content\":\" "
     "Hasher#digest(byte[])\",\"name\":\"link\",\"value\":\"Hasher#digest(byte["
     "])\"},{\"text\":\".\"},{\"text\":\"\\n *\"},{\"text\":\" "
     "\"},{\"text\":\"A nested brace expression is legal: \"},{\"content\":\" "
     "int[] xs = {1, 2, 3};\",\"name\":\"code\",\"value\":\"int[] xs = {1, 2, "
     "3};\"},{\"text\":\".\"},{\"text\":\"\\n *\"},{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" data the bytes to "
     "hash\"},{\"text\":\"\\n "
     "*\"}],\"name\":\"param\"},{\"content\":[{\"text\":\" the checksum, or "
     "\"},{\"content\":\" "
     "-1\",\"name\":\"code\",\"value\":\"-1\"},{\"text\":\" if "
     "\"},{\"content\":\" "
     "data\",\"name\":\"code\",\"value\":\"data\"},{\"text\":\" is "
     "empty\"},{\"text\":\"\\n "
     "*\"}],\"name\":\"return\"},{\"content\":[{\"text\":\" "
     "Hasher\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"see\"}],\"wrapped\":true}",
     ""},
    {"original-NoMarkers",
     "A description with no surrounding /** */ markers, as a tool feeds "
     "the\ncontent after stripping them itself.\n\n@since 1.0",
     true,
     "{\"description\":[{\"text\":\"A description with no surrounding /** */ "
     "markers, as a tool feeds the\"},{\"text\":\"\\n\"},{\"text\":\"content "
     "after stripping them "
     "itself.\"},{\"text\":\"\\n\"},{\"text\":\"\\n\"}],\"tags\":[{\"content\":"
     "[{\"text\":\" 1.0\"}],\"name\":\"since\"}],\"wrapped\":false}",
     ""},
    {"empty-short", "/**/", true,
     "{\"description\":[],\"tags\":[],\"wrapped\":true}", ""},
    {"empty-stars", "/***/", true,
     "{\"description\":[],\"tags\":[],\"wrapped\":true}", ""},
    {"plain", "/** text */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"text "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"plain-at", "/** mail a@b.test */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"mail a@b.test "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"block-only", "/**\n * @since 1.0\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "1.0\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"since\"}],\"wrapped\":true}",
     ""},
    {"blocks", "/** desc\n * @author Alice\n * @since 2\n */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"desc\"},{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" Alice\"},{\"text\":\"\\n "
     "*\"}],\"name\":\"author\"},{\"content\":[{\"text\":\" "
     "2\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"since\"}],\"wrapped\":true}",
     ""},
    {"block-email", "/**\n * @author a@b.test\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "a@b.test\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"author\"}],\"wrapped\":true}",
     ""},
    {"block-continuation",
     "/**\n * @custom alpha\n *  beta@x\n * @since 1\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" alpha\"},{\"text\":\"\\n "
     "*\"},{\"text\":\"  \"},{\"text\":\"beta@x\"},{\"text\":\"\\n "
     "*\"}],\"name\":\"custom\"},{\"content\":[{\"text\":\" "
     "1\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"since\"}],\"wrapped\":true}",
     ""},
    {"block-indented", "/**\n *   @custom text\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "text\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"custom\"}],\"wrapped\":true}",
     ""},
    {"at-middle", "/** words @custom text */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"words @custom text "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"code-email", "/** {@code a@b.test} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" "
     "a@b.test\",\"name\":\"code\",\"value\":\"a@b.test\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"code-spaces", "/** {@code   x} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\"   "
     "x\",\"name\":\"code\",\"value\":\"  x\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"code-tab", "/** {@code\t\tx} */", true,
     "{\"description\":[{\"text\":\" "
     "\"},{\"content\":\"\\t\\tx\",\"name\":\"code\",\"value\":\"\\t\\tx\"},{"
     "\"text\":\" \"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"code-empty", "/** {@code} */", true,
     "{\"description\":[{\"text\":\" "
     "\"},{\"content\":\"\",\"name\":\"code\",\"value\":\"\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"code-braces", "/** {@code {a:{b}}} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" "
     "{a:{b}}\",\"name\":\"code\",\"value\":\"{a:{b}}\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"literal-inline-open", "/** {@literal {@code x}} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" {@code "
     "x}\",\"name\":\"literal\",\"value\":\"{@code x}\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"unknown-inline", "/** {@custom a@b {c}} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" a@b "
     "{c}\",\"name\":\"custom\",\"value\":\"a@b {c}\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"unknown-name", "/** {@custom-tag2 a} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" "
     "a\",\"name\":\"custom-tag2\",\"value\":\"a\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"block-name", "/**\n * @custom-tag2 a\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "a\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"custom-tag2\"}],\"wrapped\":true}",
     ""},
    {"block-qualified", "/**\n * @custom.tag:2 a\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "a\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"custom.tag:2\"}],\"wrapped\":true}",
     ""},
    {"unicode-name", "/**\n * @标签2 文本\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "文本\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"标签2\"}],\"wrapped\":true}",
     ""},
    {"underscore-name", "/**\n * @_custom text\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "text\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"_custom\"}],\"wrapped\":true}",
     "javadoc.tag-name"},
    {"link-label", "/** {@link A label} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" A "
     "label\",\"name\":\"link\",\"value\":\"A label\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"summary-nested", "/** {@summary One {@code two}} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" One {@code "
     "two}\",\"name\":\"summary\",\"value\":\"One {@code two}\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"html-entity", "/** <p title=\"x\">a &amp; b</p> */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"<p title=\\\"x\\\">a "
     "&amp; b</p> \"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"crlf", "/**\r\n * alpha\r\n * @since 1\r\n */", true,
     "{\"description\":[{\"text\":\"\\r\\n *\"},{\"text\":\" "
     "\"},{\"text\":\"alpha\"},{\"text\":\"\\r\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "1\"},{\"text\":\"\\r\\n\"},{\"text\":\" "
     "\"}],\"name\":\"since\"}],\"wrapped\":true}",
     ""},
    {"bare-body", "alpha\n@since 1", true,
     "{\"description\":[{\"text\":\"alpha\"},{\"text\":\"\\n\"}],\"tags\":[{"
     "\"content\":[{\"text\":\" 1\"}],\"name\":\"since\"}],\"wrapped\":false}",
     ""},
    {"bare-email", "a@b\n@custom x@y", true,
     "{\"description\":[{\"text\":\"a@b\"},{\"text\":\"\\n\"}],\"tags\":[{"
     "\"content\":[{\"text\":\" "
     "x@y\"}],\"name\":\"custom\"}],\"wrapped\":false}",
     ""},
    {"bare-markers", "a /** */ z\n@since 1", true,
     "{\"description\":[{\"text\":\"a /** */ "
     "z\"},{\"text\":\"\\n\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "1\"}],\"name\":\"since\"}],\"wrapped\":false}",
     ""},
    {"blank-prefix", "\n \t/**\n * alpha\n */", true,
     "{\"description\":[{\"text\":\"\\n *\"},{\"text\":\" "
     "\"},{\"text\":\"alpha\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"long-close",
     "/** abc\n                              *********************/", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"abc\"},{\"text\":\"\\n    "
     "                          "
     "********************\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"inline-multiline", "/**\n * {@code a\n *  b}\n */", true,
     "{\"description\":[{\"text\":\"\\n *\"},{\"text\":\" \"},{\"content\":\" "
     "a\\n *  b\",\"name\":\"code\",\"value\":\"a\\n  "
     "b\"},{\"text\":\"\\n\"},{\"text\":\" \"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"inline-block-looking", "/** {@code a\n * @custom b} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" a\\n * @custom "
     "b\",\"name\":\"code\",\"value\":\"a\\n @custom b\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"link-empty", "/** {@link} */", true,
     "{\"description\":[{\"text\":\" "
     "\"},{\"content\":\"\",\"name\":\"link\",\"value\":\"\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     "javadoc.missing-reference"},
    {"docroot-content", "/** {@docRoot x} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" "
     "x\",\"name\":\"docRoot\",\"value\":\"x\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     "javadoc.unexpected-content"},
    {"inheritdoc-content", "/** {@inheritDoc x} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" "
     "x\",\"name\":\"inheritDoc\",\"value\":\"x\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     "javadoc.unexpected-content"},
    {"docroot-empty", "/** {@docRoot} */", true,
     "{\"description\":[{\"text\":\" "
     "\"},{\"content\":\"\",\"name\":\"docRoot\",\"value\":\"\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"systemproperty-empty", "/** {@systemProperty} */", true,
     "{\"description\":[{\"text\":\" "
     "\"},{\"content\":\"\",\"name\":\"systemProperty\",\"value\":\"\"},{"
     "\"text\":\" \"}],\"tags\":[],\"wrapped\":true}",
     "javadoc.missing-content"},
    {"index-empty", "/** {@index} */", true,
     "{\"description\":[{\"text\":\" "
     "\"},{\"content\":\"\",\"name\":\"index\",\"value\":\"\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     "javadoc.missing-content"},
    {"return-inline", "/** {@return a} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" "
     "a\",\"name\":\"return\",\"value\":\"a\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"param-generic", "/**\n * @param <T> type\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" <T> "
     "type\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"param\"}],\"wrapped\":true}",
     ""},
    {"unknown-inline-empty", "/** {@custom} */", true,
     "{\"description\":[{\"text\":\" "
     "\"},{\"content\":\"\",\"name\":\"custom\",\"value\":\"\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"stars-text", "/** a***b / c ** d */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"a***b / c ** d "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"bare-leading-space", "   abc\n  @since 1\n", true,
     "{\"description\":[{\"text\":\"   "
     "\"},{\"text\":\"abc\"},{\"text\":\"\\n\"}],\"tags\":[{\"content\":[{"
     "\"text\":\" "
     "1\"},{\"text\":\"\\n\"}],\"name\":\"since\"}],\"wrapped\":false}",
     ""},
    {"bare-star-lines", "a\n * plain text\n@custom x", true,
     "{\"description\":[{\"text\":\"a\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"},{\"text\":\"* plain "
     "text\"},{\"text\":\"\\n\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "x\"}],\"name\":\"custom\"}],\"wrapped\":false}",
     ""},
    {"escaped-block-at", "/**\n * @@since literal\n */", true,
     "{\"description\":[{\"text\":\"\\n *\"},{\"text\":\" "
     "\"},{\"text\":\"@@since literal\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"escaped-open", "/** {@@tag} */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"{@@tag} "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"escaped-close", "/** *@/ text */", true,
     "{\"description\":[{\"text\":\" \"},{\"text\":\"*@/ text "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"empty-docroot-multiline", "/** {@docRoot\n * } */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\"\\n * "
     "\",\"name\":\"docRoot\",\"value\":\"\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
    {"block-inline-name", "/**\n * @code value\n */", true,
     "{\"description\":[{\"text\":\"\\n "
     "*\"}],\"tags\":[{\"content\":[{\"text\":\" "
     "value\"},{\"text\":\"\\n\"},{\"text\":\" "
     "\"}],\"name\":\"code\"}],\"wrapped\":true}",
     "javadoc.inline-tag"},
    {"inline-underscore", "/** {@_tag x} */", true,
     "{\"description\":[{\"text\":\" \"},{\"content\":\" "
     "x\",\"name\":\"_tag\",\"value\":\"x\"},{\"text\":\" "
     "\"}],\"tags\":[],\"wrapped\":true}",
     "javadoc.tag-name"},
    {"empty-bare", "", true,
     "{\"description\":[],\"tags\":[],\"wrapped\":false}", ""},
    {"only-whitespace", " \t\n\n", true,
     "{\"description\":[{\"text\":\" "
     "\\t\"},{\"text\":\"\\n\"},{\"text\":\"\\n\"}],\"tags\":[],\"wrapped\":"
     "false}",
     ""},
    {"unclosed-inline", "/** {@code x */", false, nullptr, "parse-repaired"},
    {"unclosed-comment", "/** alpha", false, nullptr, "parse-repaired"},
    {"unicode-escape-tag", "/**\\u000a * \\u0040since 1 */", true,
     "{\"description\":[{\"text\":\"\\\\u000a * \\\\u0040since 1 "
     "\"}],\"tags\":[],\"wrapped\":true}",
     ""},
};
