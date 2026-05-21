#include <stdio.h>
#include <string.h>

#include "frontend_parser.h"
#include "lexer/include/lexer_tokenizer.h"
#include "error_logger/include/frontend_err_logger.h"

#include "common/keywords/include/keywords.h"
#include "libs/AST/include/tree_operations.h"

struct parser_case_t {
    const char* name;
    const char* source;
    bool expect_ok;
};

static bool run_case(const parser_case_t* test_case) {
    c_string_t buffer = { test_case->source, strlen(test_case->source) };

    vector_t tokens = {};
    vector_t diags = {};
    SIMPLE_VECTOR_INIT(&tokens, 128, lexer_token_t);
    SIMPLE_VECTOR_INIT(&diags, 64, diag_log_t);

    lexer_config_t lexer_cfg = {};
    lexer_cfg.filename = test_case->name;
    lexer_cfg.keywords = KEYWORDS;
    lexer_cfg.keywords_count = KEYWORDS_COUNT;
    lexer_cfg.ignored_words = IGNORED_KEYWORDS;
    lexer_cfg.ignored_words_count = IGNORED_KEYWORDS_COUNT;

    lexer_error_t lex_error = lexer_tokenize(buffer, &lexer_cfg, &tokens, &diags);
    bool ok = (lex_error == LEX_ERR_OK);

    u_map_t func_table = {};
    SIMPLE_U_MAP_INIT(&func_table, 128, size_t, func_decl_info_t,
                      parser_hash_size_t, parser_key_cmp_size_t);

    tree_t tree = {};
    tree.buff = buffer;
    error_code init_error = tree_init(&tree ON_TREE_DEBUG(, TREE_VER_INIT));
    if (init_error != ERROR_NO) ok = false;

    if (ok) frontend_parse_ast(&tree, &tokens, &func_table, &diags);

    bool parse_ok = ok && vector_size(&diags) == 0;
    bool case_ok = (parse_ok == test_case->expect_ok);

    printf("[parser_test] %s => %s\n", test_case->name, case_ok ? "OK" : "FAIL");

    tree_destroy(&tree);
    u_map_destroy(&func_table);
    vector_destroy(&tokens);
    vector_destroy(&diags);

    return case_ok;
}

int main() {
    logger_initialize_stream(stderr);

    const parser_case_t cases[] = {
        {
            "valid_func_with_if",
            "func main(a, b) {"
            " x = a + b;"
            " if (x) { print(x); };"
            " return x;"
            "};",
            true,
        },
        {
            "valid_proc_with_finish",
            "proc worker(x) {"
            " print(x);"
            " finish;"
            "};",
            true,
        },
        {
            "invalid_return_in_proc",
            "proc bad(x) {"
            " return x;"
            "};",
            false,
        },
        {
            "invalid_break_outside_while",
            "func bad(a) {"
            " break;"
            " return a;"
            "};",
            false,
        },
        {
            "invalid_nested_decl",
            "func outer(a) {"
            " func inner(x) { return x; };"
            " return a;"
            "};",
            false,
        },
        {
            "valid_nested_scopes_shadowing",
            "func main(a) {"
            " x = a;"
            " { x = x + 1; print(x); };"
            " return x;"
            "};",
            true,
        },
        {
            "invalid_return_inside_if_in_proc",
            "proc worker(a) {"
            " if (a) { return a; };"
            " finish;"
            "};",
            false,
        },
        {
            "invalid_break_in_scope_without_while",
            "func main(a) {"
            " { break; };"
            " return a;"
            "};",
            false,
        },
        {
            "valid_while_with_break_continue",
            "func main(a) {"
            " while (a) {"
            "   if (a) { continue; };"
            "   break;"
            " };"
            " return a;"
            "};",
            true,
        },
    };

    bool all_ok = true;
    size_t cases_count = sizeof(cases) / sizeof(cases[0]);
    for (size_t idx = 0; idx < cases_count; ++idx) {
        all_ok = run_case(&cases[idx]) && all_ok;
    }

    return all_ok ? 0 : 1;
}
