#include <stdio.h>
#include <string.h>

#include "backend.h"

#include "libs/AST/include/tree_operations.h"
#include "libs/Unordered_map/include/unordered_map.h"

static size_t hash_size_t_key(const void* key_ptr) {
    return *(const size_t*)key_ptr;
}

static bool cmp_size_t_key(const void* left_ptr, const void* right_ptr) {
    return *(const size_t*)left_ptr == *(const size_t*)right_ptr;
}

static tree_node_t* make_ident(size_t idnt_idx) {
    return init_node(IDENT, make_union_var(idnt_idx), nullptr, nullptr);
}

static tree_node_t* make_const(double value) {
    return init_node(CONSTANT, make_union_const(value), nullptr, nullptr);
}

static tree_node_t* make_func(op_code_t op, tree_node_t* left, tree_node_t* right) {
    return init_node(FUNCTION, make_union_func(op), left, right);
}

static bool contains_substr(const char* text_ptr, const char* needle_ptr) {
    return strstr(text_ptr, needle_ptr) != nullptr;
}

static bool run_backend_case(const char* case_name, tree_node_t* root_ptr,
                             const char* expected_1, const char* expected_2) {
    tree_t tree = {};
    error_code init_error = tree_init(&tree ON_TREE_DEBUG(, TREE_VER_INIT));
    if (init_error != ERROR_NO) return false;

    (void)get_or_add_ident_idx({"main", 4}, tree.ident_stack, &init_error);
    if (init_error != ERROR_NO) return false;

    tree.buff = {"", 0};
    tree.root = root_ptr;

    u_map_t func_table = {};
    SIMPLE_U_MAP_INIT(&func_table, 64, size_t, backend_func_symbol_t,
                      hash_size_t_key, cmp_size_t_key);

    FILE* asm_file = tmpfile();
    if (asm_file == nullptr) return false;

    hm_error_t backend_error = backend_emit_asm(&tree, asm_file, &func_table);
    fflush(asm_file);
    fseek(asm_file, 0, SEEK_SET);

    char asm_buff[8192] = {};
    size_t read_size = fread(asm_buff, 1, sizeof(asm_buff) - 1, asm_file);
    asm_buff[read_size] = '\0';

    bool case_ok = backend_error == HM_ERR_OK;
    case_ok = case_ok && contains_substr(asm_buff, "CALL :main");
    case_ok = case_ok && contains_substr(asm_buff, expected_1);
    case_ok = case_ok && contains_substr(asm_buff, expected_2);

    printf("[backend_test] %s => %s\n", case_name, case_ok ? "OK" : "FAIL");

    fclose(asm_file);
    u_map_destroy(&func_table);
    tree_destroy(&tree);
    return case_ok;
}

int main() {
    error_code err = ERROR_NO;
    tree_t temp_tree = {};
    tree_init(&temp_tree ON_TREE_DEBUG(, TREE_VER_INIT));
    size_t main_idx = get_or_add_ident_idx({"main", 4}, temp_tree.ident_stack, &err);
    tree_destroy(&temp_tree);
    if (err != ERROR_NO) return 1;

    tree_node_t* info_1 = make_func(OP_FUNC_INFO, nullptr, make_ident(main_idx));
    tree_node_t* expr_1 = make_func(OP_PLUS, make_const(1), make_const(2));
    tree_node_t* ret_1 = make_func(OP_RETURN, nullptr, expr_1);
    tree_node_t* decl_1 = make_func(OP_FUNC_DECL, info_1, ret_1);

    bool case_1 = run_backend_case("emit_add_return", decl_1, "ADD", "RET");

    tree_node_t* info_2 = make_func(OP_FUNC_INFO, nullptr, make_ident(main_idx));
    tree_node_t* cmp_2 = make_func(OP_LT, make_const(1), make_const(2));
    tree_node_t* print_2 = make_func(OP_PRINT, nullptr, make_const(7));
    tree_node_t* if_2 = make_func(OP_IF, cmp_2, print_2);
    tree_node_t* ret_2 = make_func(OP_RETURN, nullptr, make_const(0));
    tree_node_t* body_2 = make_func(OP_LCAT, if_2, ret_2);
    tree_node_t* decl_2 = make_func(OP_FUNC_DECL, info_2, body_2);

    bool case_2 = run_backend_case("emit_if_compare", decl_2, "JB :iftrue_", "OUT");

    return (case_1 && case_2) ? 0 : 1;
}
