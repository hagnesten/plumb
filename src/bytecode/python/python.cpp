#include "bytecode/python/python.h"
#include "base/strings/strings.h"

static constexpr uint8_t N = bytecode::PY_NONE;
static constexpr uint8_t K = bytecode::PY_CONST;
static constexpr uint8_t M = bytecode::PY_NAME;
static constexpr uint8_t L = bytecode::PY_LOCAL;
static constexpr uint8_t F = bytecode::PY_FREE;
static constexpr uint8_t FJ = bytecode::PY_FORWARD;
static constexpr uint8_t BJ = bytecode::PY_BACKWARD;
static constexpr uint8_t AJ = bytecode::PY_ABSOLUTE;
static constexpr uint8_t C = bytecode::PY_COMPARE;
static constexpr uint8_t G = bytecode::PY_GLOBAL;
static constexpr uint8_t T = bytecode::PY_ATTR;
static constexpr uint8_t O = bytecode::PY_BINARY;
static constexpr uint8_t P = bytecode::PY_PAIR;
static constexpr uint8_t S = bytecode::PY_SUPER;
static constexpr uint8_t R = bytecode::PY_RETURN;
static constexpr uint8_t X = bytecode::PY_RAISE;
static constexpr uint8_t Q = bytecode::PY_CALL;
static constexpr uint8_t A = bytecode::PY_ARGUMENT;
static constexpr uint8_t FB = bytecode::PY_FORWARD_BRANCH;
static constexpr uint8_t BB = bytecode::PY_BACKWARD_BRANCH;
static constexpr uint8_t AB = bytecode::PY_ABSOLUTE_BRANCH;

static const bytecode::python_op python38 [ ] = {
	{ 1, "POP_TOP", 0, N }, { 2, "ROT_TWO", 0, N }, { 3, "ROT_THREE", 0, N }, { 4, "DUP_TOP", 0, N }, { 5, "DUP_TOP_TWO", 0, N }, { 6, "ROT_FOUR", 0, N }, { 9, "NOP", 0, N },
	{ 10, "UNARY_POSITIVE", 0, N }, { 11, "UNARY_NEGATIVE", 0, N }, { 12, "UNARY_NOT", 0, N }, { 15, "UNARY_INVERT", 0, N }, { 16, "BINARY_MATRIX_MULTIPLY", 0, N }, { 17, "INPLACE_MATRIX_MULTIPLY", 0, N },
	{ 19, "BINARY_POWER", 0, N }, { 20, "BINARY_MULTIPLY", 0, N }, { 22, "BINARY_MODULO", 0, N }, { 23, "BINARY_ADD", 0, N }, { 24, "BINARY_SUBTRACT", 0, N }, { 25, "BINARY_SUBSCR", 0, N },
	{ 26, "BINARY_FLOOR_DIVIDE", 0, N }, { 27, "BINARY_TRUE_DIVIDE", 0, N }, { 28, "INPLACE_FLOOR_DIVIDE", 0, N }, { 29, "INPLACE_TRUE_DIVIDE", 0, N }, { 50, "GET_AITER", 0, N }, { 51, "GET_ANEXT", 0, N },
	{ 52, "BEFORE_ASYNC_WITH", 0, N }, { 53, "BEGIN_FINALLY", 0, N }, { 54, "END_ASYNC_FOR", 0, N }, { 55, "INPLACE_ADD", 0, N }, { 56, "INPLACE_SUBTRACT", 0, N }, { 57, "INPLACE_MULTIPLY", 0, N },
	{ 59, "INPLACE_MODULO", 0, N }, { 60, "STORE_SUBSCR", 0, N }, { 61, "DELETE_SUBSCR", 0, N }, { 62, "BINARY_LSHIFT", 0, N }, { 63, "BINARY_RSHIFT", 0, N }, { 64, "BINARY_AND", 0, N },
	{ 65, "BINARY_XOR", 0, N }, { 66, "BINARY_OR", 0, N }, { 67, "INPLACE_POWER", 0, N }, { 68, "GET_ITER", 0, N }, { 69, "GET_YIELD_FROM_ITER", 0, N }, { 70, "PRINT_EXPR", 0, N },
	{ 71, "LOAD_BUILD_CLASS", 0, N }, { 72, "YIELD_FROM", 0, N }, { 73, "GET_AWAITABLE", 0, N }, { 75, "INPLACE_LSHIFT", 0, N }, { 76, "INPLACE_RSHIFT", 0, N }, { 77, "INPLACE_AND", 0, N },
	{ 78, "INPLACE_XOR", 0, N }, { 79, "INPLACE_OR", 0, N }, { 81, "WITH_CLEANUP_START", 0, N }, { 82, "WITH_CLEANUP_FINISH", 0, N }, { 83, "RETURN_VALUE", 0, R }, { 84, "IMPORT_STAR", 0, N },
	{ 85, "SETUP_ANNOTATIONS", 0, N }, { 86, "YIELD_VALUE", 0, N }, { 87, "POP_BLOCK", 0, N }, { 88, "END_FINALLY", 0, N }, { 89, "POP_EXCEPT", 0, N }, { 90, "STORE_NAME", 0, M },
	{ 91, "DELETE_NAME", 0, M }, { 92, "UNPACK_SEQUENCE", 0, A }, { 93, "FOR_ITER", 0, FB }, { 94, "UNPACK_EX", 0, A }, { 95, "STORE_ATTR", 0, M }, { 96, "DELETE_ATTR", 0, M },
	{ 97, "STORE_GLOBAL", 0, M }, { 98, "DELETE_GLOBAL", 0, M }, { 100, "LOAD_CONST", 0, K }, { 101, "LOAD_NAME", 0, M }, { 102, "BUILD_TUPLE", 0, A }, { 103, "BUILD_LIST", 0, A },
	{ 104, "BUILD_SET", 0, A }, { 105, "BUILD_MAP", 0, A }, { 106, "LOAD_ATTR", 0, M }, { 107, "COMPARE_OP", 0, C }, { 108, "IMPORT_NAME", 0, M }, { 109, "IMPORT_FROM", 0, M },
	{ 110, "JUMP_FORWARD", 0, FJ }, { 111, "JUMP_IF_FALSE_OR_POP", 0, AB }, { 112, "JUMP_IF_TRUE_OR_POP", 0, AB }, { 113, "JUMP_ABSOLUTE", 0, AJ }, { 114, "POP_JUMP_IF_FALSE", 0, AB },
	{ 115, "POP_JUMP_IF_TRUE", 0, AB }, { 116, "LOAD_GLOBAL", 0, M }, { 122, "SETUP_FINALLY", 0, FB }, { 124, "LOAD_FAST", 0, L }, { 125, "STORE_FAST", 0, L }, { 126, "DELETE_FAST", 0, L },
	{ 130, "RAISE_VARARGS", 0, X }, { 131, "CALL_FUNCTION", 0, Q }, { 132, "MAKE_FUNCTION", 0, A }, { 133, "BUILD_SLICE", 0, A }, { 135, "LOAD_CLOSURE", 0, F }, { 136, "LOAD_DEREF", 0, F },
	{ 137, "STORE_DEREF", 0, F }, { 138, "DELETE_DEREF", 0, F }, { 141, "CALL_FUNCTION_KW", 0, Q }, { 142, "CALL_FUNCTION_EX", 0, Q }, { 143, "SETUP_WITH", 0, FB }, { 144, "EXTENDED_ARG", 0, A },
	{ 145, "LIST_APPEND", 0, A }, { 146, "SET_ADD", 0, A }, { 147, "MAP_ADD", 0, A }, { 148, "LOAD_CLASSDEREF", 0, F }, { 149, "BUILD_LIST_UNPACK", 0, A }, { 150, "BUILD_MAP_UNPACK", 0, A },
	{ 151, "BUILD_MAP_UNPACK_WITH_CALL", 0, A }, { 152, "BUILD_TUPLE_UNPACK", 0, A }, { 153, "BUILD_SET_UNPACK", 0, A }, { 154, "SETUP_ASYNC_WITH", 0, FB }, { 155, "FORMAT_VALUE", 0, A },
	{ 156, "BUILD_CONST_KEY_MAP", 0, A }, { 157, "BUILD_STRING", 0, A }, { 158, "BUILD_TUPLE_UNPACK_WITH_CALL", 0, A }, { 160, "LOAD_METHOD", 0, M }, { 161, "CALL_METHOD", 0, Q },
	{ 162, "CALL_FINALLY", 0, FB }, { 163, "POP_FINALLY", 0, A }
	};

static const bytecode::python_op python39 [ ] = {
	{ 1, "POP_TOP", 0, N }, { 2, "ROT_TWO", 0, N }, { 3, "ROT_THREE", 0, N }, { 4, "DUP_TOP", 0, N }, { 5, "DUP_TOP_TWO", 0, N }, { 6, "ROT_FOUR", 0, N }, { 9, "NOP", 0, N },
	{ 10, "UNARY_POSITIVE", 0, N }, { 11, "UNARY_NEGATIVE", 0, N }, { 12, "UNARY_NOT", 0, N }, { 15, "UNARY_INVERT", 0, N }, { 16, "BINARY_MATRIX_MULTIPLY", 0, N }, { 17, "INPLACE_MATRIX_MULTIPLY", 0, N },
	{ 19, "BINARY_POWER", 0, N }, { 20, "BINARY_MULTIPLY", 0, N }, { 22, "BINARY_MODULO", 0, N }, { 23, "BINARY_ADD", 0, N }, { 24, "BINARY_SUBTRACT", 0, N }, { 25, "BINARY_SUBSCR", 0, N },
	{ 26, "BINARY_FLOOR_DIVIDE", 0, N }, { 27, "BINARY_TRUE_DIVIDE", 0, N }, { 28, "INPLACE_FLOOR_DIVIDE", 0, N }, { 29, "INPLACE_TRUE_DIVIDE", 0, N }, { 30, "GET_LEN", 0, N }, { 31, "MATCH_MAPPING", 0, N },
	{ 32, "MATCH_SEQUENCE", 0, N }, { 33, "MATCH_KEYS", 0, N }, { 34, "COPY_DICT_WITHOUT_KEYS", 0, N }, { 48, "RERAISE", 0, X }, { 49, "WITH_EXCEPT_START", 0, N }, { 50, "GET_AITER", 0, N },
	{ 51, "GET_ANEXT", 0, N }, { 52, "BEFORE_ASYNC_WITH", 0, N }, { 54, "END_ASYNC_FOR", 0, N }, { 55, "INPLACE_ADD", 0, N }, { 56, "INPLACE_SUBTRACT", 0, N }, { 57, "INPLACE_MULTIPLY", 0, N },
	{ 59, "INPLACE_MODULO", 0, N }, { 60, "STORE_SUBSCR", 0, N }, { 61, "DELETE_SUBSCR", 0, N }, { 62, "BINARY_LSHIFT", 0, N }, { 63, "BINARY_RSHIFT", 0, N }, { 64, "BINARY_AND", 0, N },
	{ 65, "BINARY_XOR", 0, N }, { 66, "BINARY_OR", 0, N }, { 67, "INPLACE_POWER", 0, N }, { 68, "GET_ITER", 0, N }, { 69, "GET_YIELD_FROM_ITER", 0, N }, { 70, "PRINT_EXPR", 0, N },
	{ 71, "LOAD_BUILD_CLASS", 0, N }, { 72, "YIELD_FROM", 0, N }, { 73, "GET_AWAITABLE", 0, N }, { 74, "LOAD_ASSERTION_ERROR", 0, N }, { 75, "INPLACE_LSHIFT", 0, N }, { 76, "INPLACE_RSHIFT", 0, N },
	{ 77, "INPLACE_AND", 0, N }, { 78, "INPLACE_XOR", 0, N }, { 79, "INPLACE_OR", 0, N }, { 82, "LIST_TO_TUPLE", 0, N }, { 83, "RETURN_VALUE", 0, R }, { 84, "IMPORT_STAR", 0, N },
	{ 85, "SETUP_ANNOTATIONS", 0, N }, { 86, "YIELD_VALUE", 0, N }, { 87, "POP_BLOCK", 0, N }, { 89, "POP_EXCEPT", 0, N }, { 90, "STORE_NAME", 0, M }, { 91, "DELETE_NAME", 0, M },
	{ 92, "UNPACK_SEQUENCE", 0, A }, { 93, "FOR_ITER", 0, FB }, { 94, "UNPACK_EX", 0, A }, { 95, "STORE_ATTR", 0, M }, { 96, "DELETE_ATTR", 0, M }, { 97, "STORE_GLOBAL", 0, M },
	{ 98, "DELETE_GLOBAL", 0, M }, { 99, "ROT_N", 0, A }, { 100, "LOAD_CONST", 0, K }, { 101, "LOAD_NAME", 0, M }, { 102, "BUILD_TUPLE", 0, A }, { 103, "BUILD_LIST", 0, A },
	{ 104, "BUILD_SET", 0, A }, { 105, "BUILD_MAP", 0, A }, { 106, "LOAD_ATTR", 0, M }, { 107, "COMPARE_OP", 0, C }, { 108, "IMPORT_NAME", 0, M }, { 109, "IMPORT_FROM", 0, M },
	{ 110, "JUMP_FORWARD", 0, FJ }, { 111, "JUMP_IF_FALSE_OR_POP", 0, AB }, { 112, "JUMP_IF_TRUE_OR_POP", 0, AB }, { 113, "JUMP_ABSOLUTE", 0, AJ }, { 114, "POP_JUMP_IF_FALSE", 0, AB },
	{ 115, "POP_JUMP_IF_TRUE", 0, AB }, { 116, "LOAD_GLOBAL", 0, M }, { 117, "IS_OP", 0, A }, { 118, "CONTAINS_OP", 0, A }, { 119, "RERAISE", 0, X }, { 121, "JUMP_IF_NOT_EXC_MATCH", 0, AB },
	{ 122, "SETUP_FINALLY", 0, FB }, { 124, "LOAD_FAST", 0, L }, { 125, "STORE_FAST", 0, L }, { 126, "DELETE_FAST", 0, L }, { 129, "GEN_START", 0, A }, { 130, "RAISE_VARARGS", 0, X },
	{ 131, "CALL_FUNCTION", 0, Q }, { 132, "MAKE_FUNCTION", 0, A }, { 133, "BUILD_SLICE", 0, A }, { 135, "LOAD_CLOSURE", 0, F }, { 136, "LOAD_DEREF", 0, F }, { 137, "STORE_DEREF", 0, F },
	{ 138, "DELETE_DEREF", 0, F }, { 141, "CALL_FUNCTION_KW", 0, Q }, { 142, "CALL_FUNCTION_EX", 0, Q }, { 143, "SETUP_WITH", 0, FB }, { 144, "EXTENDED_ARG", 0, A }, { 145, "LIST_APPEND", 0, A },
	{ 146, "SET_ADD", 0, A }, { 147, "MAP_ADD", 0, A }, { 148, "LOAD_CLASSDEREF", 0, F }, { 152, "MATCH_CLASS", 0, A }, { 154, "SETUP_ASYNC_WITH", 0, FB }, { 155, "FORMAT_VALUE", 0, A },
	{ 156, "BUILD_CONST_KEY_MAP", 0, A }, { 157, "BUILD_STRING", 0, A }, { 160, "LOAD_METHOD", 0, M }, { 161, "CALL_METHOD", 0, Q }, { 162, "LIST_EXTEND", 0, A }, { 163, "SET_UPDATE", 0, A },
	{ 164, "DICT_MERGE", 0, A }, { 165, "DICT_UPDATE", 0, A }
	};

static const bytecode::python_op python311 [ ] = {
	{ 0, "CACHE", 0, N }, { 1, "POP_TOP", 0, N }, { 2, "PUSH_NULL", 0, N }, { 9, "NOP", 0, N }, { 10, "UNARY_POSITIVE", 0, N }, { 11, "UNARY_NEGATIVE", 0, N }, { 12, "UNARY_NOT", 0, N },
	{ 15, "UNARY_INVERT", 0, N }, { 25, "BINARY_SUBSCR", 4, N }, { 30, "GET_LEN", 0, N }, { 31, "MATCH_MAPPING", 0, N }, { 32, "MATCH_SEQUENCE", 0, N }, { 33, "MATCH_KEYS", 0, N },
	{ 35, "PUSH_EXC_INFO", 0, N }, { 36, "CHECK_EXC_MATCH", 0, N }, { 37, "CHECK_EG_MATCH", 0, N }, { 49, "WITH_EXCEPT_START", 0, N }, { 50, "GET_AITER", 0, N }, { 51, "GET_ANEXT", 0, N },
	{ 52, "BEFORE_ASYNC_WITH", 0, N }, { 53, "BEFORE_WITH", 0, N }, { 54, "END_ASYNC_FOR", 0, N }, { 60, "STORE_SUBSCR", 1, N }, { 61, "DELETE_SUBSCR", 0, N }, { 68, "GET_ITER", 0, N },
	{ 69, "GET_YIELD_FROM_ITER", 0, N }, { 70, "PRINT_EXPR", 0, N }, { 71, "LOAD_BUILD_CLASS", 0, N }, { 74, "LOAD_ASSERTION_ERROR", 0, N }, { 75, "RETURN_GENERATOR", 0, N }, { 82, "LIST_TO_TUPLE", 0, N },
	{ 83, "RETURN_VALUE", 0, R }, { 84, "IMPORT_STAR", 0, N }, { 85, "SETUP_ANNOTATIONS", 0, N }, { 86, "YIELD_VALUE", 0, N }, { 87, "ASYNC_GEN_WRAP", 0, N }, { 88, "PREP_RERAISE_STAR", 0, N },
	{ 89, "POP_EXCEPT", 0, N }, { 90, "STORE_NAME", 0, M }, { 91, "DELETE_NAME", 0, M }, { 92, "UNPACK_SEQUENCE", 1, A }, { 93, "FOR_ITER", 0, FB }, { 94, "UNPACK_EX", 0, A },
	{ 95, "STORE_ATTR", 4, M }, { 96, "DELETE_ATTR", 0, M }, { 97, "STORE_GLOBAL", 0, M }, { 98, "DELETE_GLOBAL", 0, M }, { 99, "SWAP", 0, A }, { 100, "LOAD_CONST", 0, K },
	{ 101, "LOAD_NAME", 0, M }, { 102, "BUILD_TUPLE", 0, A }, { 103, "BUILD_LIST", 0, A }, { 104, "BUILD_SET", 0, A }, { 105, "BUILD_MAP", 0, A }, { 106, "LOAD_ATTR", 4, M },
	{ 107, "COMPARE_OP", 2, C }, { 108, "IMPORT_NAME", 0, M }, { 109, "IMPORT_FROM", 0, M }, { 110, "JUMP_FORWARD", 0, FJ }, { 111, "JUMP_IF_FALSE_OR_POP", 0, FB }, { 112, "JUMP_IF_TRUE_OR_POP", 0, FB },
	{ 114, "POP_JUMP_FORWARD_IF_FALSE", 0, FB }, { 115, "POP_JUMP_FORWARD_IF_TRUE", 0, FB }, { 116, "LOAD_GLOBAL", 5, G }, { 117, "IS_OP", 0, A }, { 118, "CONTAINS_OP", 0, A }, { 119, "RERAISE", 0, X },
	{ 120, "COPY", 0, A }, { 122, "BINARY_OP", 1, O }, { 123, "SEND", 0, FB }, { 124, "LOAD_FAST", 0, L }, { 125, "STORE_FAST", 0, L }, { 126, "DELETE_FAST", 0, L },
	{ 128, "POP_JUMP_FORWARD_IF_NOT_NONE", 0, FB }, { 129, "POP_JUMP_FORWARD_IF_NONE", 0, FB }, { 130, "RAISE_VARARGS", 0, X }, { 131, "GET_AWAITABLE", 0, A }, { 132, "MAKE_FUNCTION", 0, A },
	{ 133, "BUILD_SLICE", 0, A }, { 134, "JUMP_BACKWARD_NO_INTERRUPT", 0, BJ }, { 135, "MAKE_CELL", 0, F }, { 136, "LOAD_CLOSURE", 0, F }, { 137, "LOAD_DEREF", 0, F }, { 138, "STORE_DEREF", 0, F },
	{ 139, "DELETE_DEREF", 0, F }, { 140, "JUMP_BACKWARD", 0, BJ }, { 142, "CALL_FUNCTION_EX", 0, Q }, { 144, "EXTENDED_ARG", 0, A }, { 145, "LIST_APPEND", 0, A }, { 146, "SET_ADD", 0, A },
	{ 147, "MAP_ADD", 0, A }, { 148, "LOAD_CLASSDEREF", 0, F }, { 149, "COPY_FREE_VARS", 0, A }, { 151, "RESUME", 0, A }, { 152, "MATCH_CLASS", 0, A }, { 155, "FORMAT_VALUE", 0, A },
	{ 156, "BUILD_CONST_KEY_MAP", 0, A }, { 157, "BUILD_STRING", 0, A }, { 160, "LOAD_METHOD", 10, M }, { 162, "LIST_EXTEND", 0, A }, { 163, "SET_UPDATE", 0, A }, { 164, "DICT_MERGE", 0, A },
	{ 165, "DICT_UPDATE", 0, A }, { 166, "PRECALL", 1, A }, { 171, "CALL", 4, Q }, { 172, "KW_NAMES", 0, K }, { 173, "POP_JUMP_BACKWARD_IF_NOT_NONE", 0, BB }, { 174, "POP_JUMP_BACKWARD_IF_NONE", 0, BB },
	{ 175, "POP_JUMP_BACKWARD_IF_FALSE", 0, BB }, { 176, "POP_JUMP_BACKWARD_IF_TRUE", 0, BB }
	};

static const bytecode::python_op python312 [ ] = {
	{ 0, "CACHE", 0, N }, { 1, "POP_TOP", 0, N }, { 2, "PUSH_NULL", 0, N }, { 3, "INTERPRETER_EXIT", 0, N }, { 4, "END_FOR", 0, N }, { 5, "END_SEND", 0, N }, { 9, "NOP", 0, N },
	{ 11, "UNARY_NEGATIVE", 0, N }, { 12, "UNARY_NOT", 0, N }, { 15, "UNARY_INVERT", 0, N }, { 17, "RESERVED", 0, N }, { 25, "BINARY_SUBSCR", 1, N }, { 26, "BINARY_SLICE", 0, N },
	{ 27, "STORE_SLICE", 0, N }, { 30, "GET_LEN", 0, N }, { 31, "MATCH_MAPPING", 0, N }, { 32, "MATCH_SEQUENCE", 0, N }, { 33, "MATCH_KEYS", 0, N }, { 35, "PUSH_EXC_INFO", 0, N },
	{ 36, "CHECK_EXC_MATCH", 0, N }, { 37, "CHECK_EG_MATCH", 0, N }, { 49, "WITH_EXCEPT_START", 0, N }, { 50, "GET_AITER", 0, N }, { 51, "GET_ANEXT", 0, N }, { 52, "BEFORE_ASYNC_WITH", 0, N },
	{ 53, "BEFORE_WITH", 0, N }, { 54, "END_ASYNC_FOR", 0, N }, { 55, "CLEANUP_THROW", 0, N }, { 60, "STORE_SUBSCR", 1, N }, { 61, "DELETE_SUBSCR", 0, N }, { 68, "GET_ITER", 0, N },
	{ 69, "GET_YIELD_FROM_ITER", 0, N }, { 71, "LOAD_BUILD_CLASS", 0, N }, { 74, "LOAD_ASSERTION_ERROR", 0, N }, { 75, "RETURN_GENERATOR", 0, N }, { 83, "RETURN_VALUE", 0, R }, { 85, "SETUP_ANNOTATIONS", 0, N },
	{ 87, "LOAD_LOCALS", 0, N }, { 89, "POP_EXCEPT", 0, N }, { 90, "STORE_NAME", 0, M }, { 91, "DELETE_NAME", 0, M }, { 92, "UNPACK_SEQUENCE", 1, A }, { 93, "FOR_ITER", 1, FB },
	{ 94, "UNPACK_EX", 0, A }, { 95, "STORE_ATTR", 4, M }, { 96, "DELETE_ATTR", 0, M }, { 97, "STORE_GLOBAL", 0, M }, { 98, "DELETE_GLOBAL", 0, M }, { 99, "SWAP", 0, A },
	{ 100, "LOAD_CONST", 0, K }, { 101, "LOAD_NAME", 0, M }, { 102, "BUILD_TUPLE", 0, A }, { 103, "BUILD_LIST", 0, A }, { 104, "BUILD_SET", 0, A }, { 105, "BUILD_MAP", 0, A },
	{ 106, "LOAD_ATTR", 9, T }, { 107, "COMPARE_OP", 1, C }, { 108, "IMPORT_NAME", 0, M }, { 109, "IMPORT_FROM", 0, M }, { 110, "JUMP_FORWARD", 0, FJ }, { 114, "POP_JUMP_IF_FALSE", 0, FB },
	{ 115, "POP_JUMP_IF_TRUE", 0, FB }, { 116, "LOAD_GLOBAL", 4, G }, { 117, "IS_OP", 0, A }, { 118, "CONTAINS_OP", 0, A }, { 119, "RERAISE", 0, X }, { 120, "COPY", 0, A },
	{ 121, "RETURN_CONST", 0, K }, { 122, "BINARY_OP", 1, O }, { 123, "SEND", 1, FB }, { 124, "LOAD_FAST", 0, L }, { 125, "STORE_FAST", 0, L }, { 126, "DELETE_FAST", 0, L },
	{ 127, "LOAD_FAST_CHECK", 0, L }, { 128, "POP_JUMP_IF_NOT_NONE", 0, FB }, { 129, "POP_JUMP_IF_NONE", 0, FB }, { 130, "RAISE_VARARGS", 0, X }, { 131, "GET_AWAITABLE", 0, A }, { 132, "MAKE_FUNCTION", 0, A },
	{ 133, "BUILD_SLICE", 0, A }, { 134, "JUMP_BACKWARD_NO_INTERRUPT", 0, BJ }, { 135, "MAKE_CELL", 0, F }, { 136, "LOAD_CLOSURE", 0, F }, { 137, "LOAD_DEREF", 0, F }, { 138, "STORE_DEREF", 0, F },
	{ 139, "DELETE_DEREF", 0, F }, { 140, "JUMP_BACKWARD", 0, BJ }, { 141, "LOAD_SUPER_ATTR", 1, S }, { 142, "CALL_FUNCTION_EX", 0, Q }, { 143, "LOAD_FAST_AND_CLEAR", 0, L }, { 144, "EXTENDED_ARG", 0, A },
	{ 145, "LIST_APPEND", 0, A }, { 146, "SET_ADD", 0, A }, { 147, "MAP_ADD", 0, A }, { 149, "COPY_FREE_VARS", 0, A }, { 150, "YIELD_VALUE", 0, A }, { 151, "RESUME", 0, A },
	{ 152, "MATCH_CLASS", 0, A }, { 155, "FORMAT_VALUE", 0, A }, { 156, "BUILD_CONST_KEY_MAP", 0, A }, { 157, "BUILD_STRING", 0, A }, { 162, "LIST_EXTEND", 0, A }, { 163, "SET_UPDATE", 0, A },
	{ 164, "DICT_MERGE", 0, A }, { 165, "DICT_UPDATE", 0, A }, { 171, "CALL", 3, Q }, { 172, "KW_NAMES", 0, K }, { 173, "CALL_INTRINSIC_1", 0, A }, { 174, "CALL_INTRINSIC_2", 0, A },
	{ 175, "LOAD_FROM_DICT_OR_GLOBALS", 0, M }, { 176, "LOAD_FROM_DICT_OR_DEREF", 0, F }
	};

static const bytecode::python_op python313 [ ] = {
	{ 0, "CACHE", 0, N }, { 1, "BEFORE_ASYNC_WITH", 0, N }, { 2, "BEFORE_WITH", 0, N }, { 3, "BINARY_OP_INPLACE_ADD_UNICODE", 0, N }, { 4, "BINARY_SLICE", 0, N }, { 5, "BINARY_SUBSCR", 1, N },
	{ 6, "CHECK_EG_MATCH", 0, N }, { 7, "CHECK_EXC_MATCH", 0, N }, { 8, "CLEANUP_THROW", 0, N }, { 9, "DELETE_SUBSCR", 0, N }, { 10, "END_ASYNC_FOR", 0, N }, { 11, "END_FOR", 0, N },
	{ 12, "END_SEND", 0, N }, { 13, "EXIT_INIT_CHECK", 0, N }, { 14, "FORMAT_SIMPLE", 0, N }, { 15, "FORMAT_WITH_SPEC", 0, N }, { 16, "GET_AITER", 0, N }, { 17, "RESERVED", 0, N },
	{ 18, "GET_ANEXT", 0, N }, { 19, "GET_ITER", 0, N }, { 20, "GET_LEN", 0, N }, { 21, "GET_YIELD_FROM_ITER", 0, N }, { 22, "INTERPRETER_EXIT", 0, N }, { 23, "LOAD_ASSERTION_ERROR", 0, N },
	{ 24, "LOAD_BUILD_CLASS", 0, N }, { 25, "LOAD_LOCALS", 0, N }, { 26, "MAKE_FUNCTION", 0, N }, { 27, "MATCH_KEYS", 0, N }, { 28, "MATCH_MAPPING", 0, N }, { 29, "MATCH_SEQUENCE", 0, N },
	{ 30, "NOP", 0, N }, { 31, "POP_EXCEPT", 0, N }, { 32, "POP_TOP", 0, N }, { 33, "PUSH_EXC_INFO", 0, N }, { 34, "PUSH_NULL", 0, N }, { 35, "RETURN_GENERATOR", 0, N },
	{ 36, "RETURN_VALUE", 0, R }, { 37, "SETUP_ANNOTATIONS", 0, N }, { 38, "STORE_SLICE", 0, N }, { 39, "STORE_SUBSCR", 1, N }, { 40, "TO_BOOL", 3, N }, { 41, "UNARY_INVERT", 0, N },
	{ 42, "UNARY_NEGATIVE", 0, N }, { 43, "UNARY_NOT", 0, N }, { 44, "WITH_EXCEPT_START", 0, N }, { 45, "BINARY_OP", 1, O }, { 46, "BUILD_CONST_KEY_MAP", 0, A }, { 47, "BUILD_LIST", 0, A },
	{ 48, "BUILD_MAP", 0, A }, { 49, "BUILD_SET", 0, A }, { 50, "BUILD_SLICE", 0, A }, { 51, "BUILD_STRING", 0, A }, { 52, "BUILD_TUPLE", 0, A }, { 53, "CALL", 3, Q },
	{ 54, "CALL_FUNCTION_EX", 0, Q }, { 55, "CALL_INTRINSIC_1", 0, A }, { 56, "CALL_INTRINSIC_2", 0, A }, { 57, "CALL_KW", 0, Q }, { 58, "COMPARE_OP", 1, C }, { 59, "CONTAINS_OP", 1, A },
	{ 60, "CONVERT_VALUE", 0, A }, { 61, "COPY", 0, A }, { 62, "COPY_FREE_VARS", 0, A }, { 63, "DELETE_ATTR", 0, M }, { 64, "DELETE_DEREF", 0, F }, { 65, "DELETE_FAST", 0, L },
	{ 66, "DELETE_GLOBAL", 0, M }, { 67, "DELETE_NAME", 0, M }, { 68, "DICT_MERGE", 0, A }, { 69, "DICT_UPDATE", 0, A }, { 70, "ENTER_EXECUTOR", 0, A }, { 71, "EXTENDED_ARG", 0, A },
	{ 72, "FOR_ITER", 1, FB }, { 73, "GET_AWAITABLE", 0, A }, { 74, "IMPORT_FROM", 0, M }, { 75, "IMPORT_NAME", 0, M }, { 76, "IS_OP", 0, A }, { 77, "JUMP_BACKWARD", 1, BJ },
	{ 78, "JUMP_BACKWARD_NO_INTERRUPT", 0, BJ }, { 79, "JUMP_FORWARD", 0, FJ }, { 80, "LIST_APPEND", 0, A }, { 81, "LIST_EXTEND", 0, A }, { 82, "LOAD_ATTR", 9, T }, { 83, "LOAD_CONST", 0, K },
	{ 84, "LOAD_DEREF", 0, F }, { 85, "LOAD_FAST", 0, L }, { 86, "LOAD_FAST_AND_CLEAR", 0, L }, { 87, "LOAD_FAST_CHECK", 0, L }, { 88, "LOAD_FAST_LOAD_FAST", 0, P }, { 89, "LOAD_FROM_DICT_OR_DEREF", 0, F },
	{ 90, "LOAD_FROM_DICT_OR_GLOBALS", 0, M }, { 91, "LOAD_GLOBAL", 4, G }, { 92, "LOAD_NAME", 0, M }, { 93, "LOAD_SUPER_ATTR", 1, S }, { 94, "MAKE_CELL", 0, F }, { 95, "MAP_ADD", 0, A },
	{ 96, "MATCH_CLASS", 0, A }, { 97, "POP_JUMP_IF_FALSE", 1, FB }, { 98, "POP_JUMP_IF_NONE", 1, FB }, { 99, "POP_JUMP_IF_NOT_NONE", 1, FB }, { 100, "POP_JUMP_IF_TRUE", 1, FB }, { 101, "RAISE_VARARGS", 0, X },
	{ 102, "RERAISE", 0, X }, { 103, "RETURN_CONST", 0, K }, { 104, "SEND", 1, FB }, { 105, "SET_ADD", 0, A }, { 106, "SET_FUNCTION_ATTRIBUTE", 0, A }, { 107, "SET_UPDATE", 0, A },
	{ 108, "STORE_ATTR", 4, M }, { 109, "STORE_DEREF", 0, F }, { 110, "STORE_FAST", 0, L }, { 111, "STORE_FAST_LOAD_FAST", 0, P }, { 112, "STORE_FAST_STORE_FAST", 0, P }, { 113, "STORE_GLOBAL", 0, M },
	{ 114, "STORE_NAME", 0, M }, { 115, "SWAP", 0, A }, { 116, "UNPACK_EX", 0, A }, { 117, "UNPACK_SEQUENCE", 1, A }, { 118, "YIELD_VALUE", 0, A }, { 149, "RESUME", 0, A }
	};

static const bytecode::python_op python314 [ ] = {
	{ 0, "CACHE", 0, N }, { 1, "BINARY_SLICE", 0, N }, { 2, "BUILD_TEMPLATE", 0, N }, { 4, "CALL_FUNCTION_EX", 0, Q }, { 5, "CHECK_EG_MATCH", 0, N }, { 6, "CHECK_EXC_MATCH", 0, N },
	{ 7, "CLEANUP_THROW", 0, N }, { 8, "DELETE_SUBSCR", 0, N }, { 9, "END_FOR", 0, N }, { 10, "END_SEND", 0, N }, { 11, "EXIT_INIT_CHECK", 0, N }, { 12, "FORMAT_SIMPLE", 0, N },
	{ 13, "FORMAT_WITH_SPEC", 0, N }, { 14, "GET_AITER", 0, N }, { 15, "GET_ANEXT", 0, N }, { 16, "GET_ITER", 0, N }, { 17, "RESERVED", 0, N }, { 18, "GET_LEN", 0, N },
	{ 19, "GET_YIELD_FROM_ITER", 0, N }, { 20, "INTERPRETER_EXIT", 0, N }, { 21, "LOAD_BUILD_CLASS", 0, N }, { 22, "LOAD_LOCALS", 0, N }, { 23, "MAKE_FUNCTION", 0, N }, { 24, "MATCH_KEYS", 0, N },
	{ 25, "MATCH_MAPPING", 0, N }, { 26, "MATCH_SEQUENCE", 0, N }, { 27, "NOP", 0, N }, { 28, "NOT_TAKEN", 0, N }, { 29, "POP_EXCEPT", 0, N }, { 30, "POP_ITER", 0, N },
	{ 31, "POP_TOP", 0, N }, { 32, "PUSH_EXC_INFO", 0, N }, { 33, "PUSH_NULL", 0, N }, { 34, "RETURN_GENERATOR", 0, N }, { 35, "RETURN_VALUE", 0, R }, { 36, "SETUP_ANNOTATIONS", 0, N },
	{ 37, "STORE_SLICE", 0, N }, { 38, "STORE_SUBSCR", 1, N }, { 39, "TO_BOOL", 3, N }, { 40, "UNARY_INVERT", 0, N }, { 41, "UNARY_NEGATIVE", 0, N }, { 42, "UNARY_NOT", 0, N },
	{ 43, "WITH_EXCEPT_START", 0, N }, { 44, "BINARY_OP", 5, O }, { 45, "BUILD_INTERPOLATION", 0, A }, { 46, "BUILD_LIST", 0, A }, { 47, "BUILD_MAP", 0, A }, { 48, "BUILD_SET", 0, A },
	{ 49, "BUILD_SLICE", 0, A }, { 50, "BUILD_STRING", 0, A }, { 51, "BUILD_TUPLE", 0, A }, { 52, "CALL", 3, Q }, { 53, "CALL_INTRINSIC_1", 0, A }, { 54, "CALL_INTRINSIC_2", 0, A },
	{ 55, "CALL_KW", 3, Q }, { 56, "COMPARE_OP", 1, C }, { 57, "CONTAINS_OP", 1, A }, { 58, "CONVERT_VALUE", 0, A }, { 59, "COPY", 0, A }, { 60, "COPY_FREE_VARS", 0, A },
	{ 61, "DELETE_ATTR", 0, M }, { 62, "DELETE_DEREF", 0, F }, { 63, "DELETE_FAST", 0, L }, { 64, "DELETE_GLOBAL", 0, M }, { 65, "DELETE_NAME", 0, M }, { 66, "DICT_MERGE", 0, A },
	{ 67, "DICT_UPDATE", 0, A }, { 68, "END_ASYNC_FOR", 0, A }, { 69, "EXTENDED_ARG", 0, A }, { 70, "FOR_ITER", 1, FB }, { 71, "GET_AWAITABLE", 0, A }, { 72, "IMPORT_FROM", 0, M },
	{ 73, "IMPORT_NAME", 0, M }, { 74, "IS_OP", 0, A }, { 75, "JUMP_BACKWARD", 1, BJ }, { 76, "JUMP_BACKWARD_NO_INTERRUPT", 0, BJ }, { 77, "JUMP_FORWARD", 0, FJ }, { 78, "LIST_APPEND", 0, A },
	{ 79, "LIST_EXTEND", 0, A }, { 80, "LOAD_ATTR", 9, T }, { 81, "LOAD_COMMON_CONSTANT", 0, A }, { 82, "LOAD_CONST", 0, K }, { 83, "LOAD_DEREF", 0, F }, { 84, "LOAD_FAST", 0, L },
	{ 85, "LOAD_FAST_AND_CLEAR", 0, L }, { 86, "LOAD_FAST_BORROW", 0, L }, { 87, "LOAD_FAST_BORROW_LOAD_FAST_BORROW", 0, P }, { 88, "LOAD_FAST_CHECK", 0, L }, { 89, "LOAD_FAST_LOAD_FAST", 0, P }, { 90, "LOAD_FROM_DICT_OR_DEREF", 0, F },
	{ 91, "LOAD_FROM_DICT_OR_GLOBALS", 0, M }, { 92, "LOAD_GLOBAL", 4, G }, { 93, "LOAD_NAME", 0, M }, { 94, "LOAD_SMALL_INT", 0, A }, { 95, "LOAD_SPECIAL", 0, A }, { 96, "LOAD_SUPER_ATTR", 1, S },
	{ 97, "MAKE_CELL", 0, F }, { 98, "MAP_ADD", 0, A }, { 99, "MATCH_CLASS", 0, A }, { 100, "POP_JUMP_IF_FALSE", 1, FB }, { 101, "POP_JUMP_IF_NONE", 1, FB }, { 102, "POP_JUMP_IF_NOT_NONE", 1, FB },
	{ 103, "POP_JUMP_IF_TRUE", 1, FB }, { 104, "RAISE_VARARGS", 0, X }, { 105, "RERAISE", 0, X }, { 106, "SEND", 1, FB }, { 107, "SET_ADD", 0, A }, { 108, "SET_FUNCTION_ATTRIBUTE", 0, A },
	{ 109, "SET_UPDATE", 0, A }, { 110, "STORE_ATTR", 4, M }, { 111, "STORE_DEREF", 0, F }, { 112, "STORE_FAST", 0, L }, { 113, "STORE_FAST_LOAD_FAST", 0, P }, { 114, "STORE_FAST_STORE_FAST", 0, P },
	{ 115, "STORE_GLOBAL", 0, M }, { 116, "STORE_NAME", 0, M }, { 117, "SWAP", 0, A }, { 118, "UNPACK_EX", 0, A }, { 119, "UNPACK_SEQUENCE", 1, A }, { 120, "YIELD_VALUE", 0, A },
	{ 128, "RESUME", 0, A }
	};

static const char* const compare_ops [ 6 ] = { "<", "<=", "==", "!=", ">", ">=" };

static const char* const binary_ops [ 27 ] = { "+", "&", "//", "<<", "@", "*", "%", "|", "**", ">>", "-", "/", "^", "+=", "&=", "//=", "<<=", "@=", "*=", "%=", "|=", "**=", ">>=", "-=", "/=", "^=", "[]" };

int32_t bytecode::python_minor ( uint32_t magic ) {

	if ( magic >= 3400 && magic < 3420 )
		return 8;

	if ( magic >= 3420 && magic < 3430 )
		return 9;

	if ( magic >= 3430 && magic < 3450 )
		return 10;

	if ( magic >= 3450 && magic < 3500 )
		return 11;

	if ( magic >= 3500 && magic < 3550 )
		return 12;

	if ( magic >= 3550 && magic < 3600 )
		return 13;

	if ( magic >= 3600 && magic < 3700 )
		return 14;

	return 0;

}

const bytecode::python_op* bytecode::python_table ( int32_t minor, int32_t& count ) {

	switch ( minor ) {

		case 8: count = static_cast < int32_t > ( sizeof ( python38 ) / sizeof ( python38 [ 0 ] ) ); return python38;
		case 9:
		case 10: count = static_cast < int32_t > ( sizeof ( python39 ) / sizeof ( python39 [ 0 ] ) ); return python39;
		case 11: count = static_cast < int32_t > ( sizeof ( python311 ) / sizeof ( python311 [ 0 ] ) ); return python311;
		case 12: count = static_cast < int32_t > ( sizeof ( python312 ) / sizeof ( python312 [ 0 ] ) ); return python312;
		case 13: count = static_cast < int32_t > ( sizeof ( python313 ) / sizeof ( python313 [ 0 ] ) ); return python313;
		case 14: count = static_cast < int32_t > ( sizeof ( python314 ) / sizeof ( python314 [ 0 ] ) ); return python314;
		default: count = 0; return nullptr;

	}

}

const bytecode::python_op* bytecode::python_find ( int32_t minor, uint32_t code ) {

	int32_t count = 0;
	const python_op* table = python_table ( minor, count );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( table [ i ].code != code )
			continue;

		if ( minor == 9 && ( code == 30 || code == 31 || code == 32 || code == 33 || code == 34 || code == 99 || code == 119 || code == 129 || code == 152 ) )
			return nullptr;

		if ( minor == 10 && code == 48 )
			return nullptr;

		return &table [ i ];

	}

	return nullptr;

}

void bytecode::python_item ( const base::list < base::text >* list, int64_t index, instruction& out ) {

	int32_t n = 0;

	while ( out.text [ n ] )
		n++;

	const wchar_t* text = list && index >= 0 && index < list->count ( ) ? ( *list ) [ static_cast < size_t > ( index ) ].get ( ) : nullptr;

	if ( !text )
		return;

	const wchar_t* open = L" (";

	for ( int32_t k = 0; open [ k ] && n < 189; k++ )
		out.text [ n++ ] = open [ k ];

	for ( int32_t k = 0; text [ k ] && n < 188; k++ )
		out.text [ n++ ] = text [ k ];

	out.text [ n++ ] = L')';
	out.text [ n ] = 0;

}

bool bytecode::python_decode ( const python_code& unit, uint64_t offset, uint64_t origin, instruction& out ) {

	out = instruction ( );

	if ( offset + 2 > unit.size || ( offset & 1 ) )
		return false;

	uint32_t code = unit.code [ offset ];
	int64_t argument = unit.code [ offset + 1 ];

	for ( uint64_t back = offset; back >= 2; back -= 2 ) {

		uint32_t previous = unit.code [ back - 2 ];
		const python_op* found = python_find ( unit.minor, previous );

		if ( !found || !base::same_text ( found->name, "EXTENDED_ARG" ) )
			break;

		argument |= static_cast < int64_t > ( unit.code [ back - 1 ] ) << ( 8 * ( ( offset - back ) / 2 + 1 ) );

	}

	const python_op* op = python_find ( unit.minor, code );

	out.opcode = code;
	out.argument = argument;
	out.name = op ? op->name : "<unknown>";
	out.length = 2 + ( op ? op->cache * 2u : 0u );

	if ( offset + out.length > unit.size )
		out.length = static_cast < uint32_t > ( unit.size - offset );

	bool argued = unit.minor >= 13 ? code >= ( unit.minor >= 14 ? 44u : 45u ) : code >= 90;

	if ( !op || !argued ) {

		if ( op && op->kind == PY_RETURN )
			out.control = flow::RETURN;

		return true;

	}

	out.has_operand = true;

	int32_t n = 0;
	char digits [ 24 ];
	int32_t d = 0;
	int64_t shown = argument;

	do {

		digits [ d++ ] = static_cast < char > ( '0' + shown % 10 );
		shown /= 10;

	} while ( shown && d < 20 );

	while ( d )
		out.text [ n++ ] = static_cast < wchar_t > ( digits [ --d ] );

	out.text [ n ] = 0;

	uint64_t after = origin + offset + out.length;
	uint64_t unit_size = unit.minor >= 10 ? 2 : 1;

	switch ( op->kind ) {

		case PY_CONST:
			python_item ( unit.constants, argument, out );

			if ( base::same_text ( op->name, "RETURN_CONST" ) )
				out.control = flow::RETURN;

			break;

		case PY_NAME:
			python_item ( unit.names, argument, out );
			break;

		case PY_GLOBAL:
			python_item ( unit.names, argument >> 1, out );
			break;

		case PY_ATTR:
			python_item ( unit.names, argument >> 1, out );
			break;

		case PY_SUPER:
			python_item ( unit.names, argument >> 2, out );
			break;

		case PY_LOCAL:
			python_item ( unit.locals, argument, out );
			break;

		case PY_FREE:
			python_item ( unit.minor >= 11 ? unit.locals : unit.cells, argument, out );
			break;

		case PY_PAIR:
			python_item ( unit.locals, argument >> 4, out );
			python_item ( unit.locals, argument & 15, out );
			break;

		case PY_COMPARE: {

			int64_t index = unit.minor >= 13 ? argument >> 5 : ( unit.minor == 12 ? argument >> 4 : argument );
			const char* text = index >= 0 && index < 6 ? compare_ops [ index ] : nullptr;

			if ( text ) {

				out.text [ n++ ] = L' ';
				out.text [ n++ ] = L'(';

				for ( int32_t k = 0; text [ k ]; k++ )
					out.text [ n++ ] = static_cast < wchar_t > ( text [ k ] );

				out.text [ n++ ] = L')';
				out.text [ n ] = 0;

			}

			break;

		}

		case PY_BINARY: {

			const char* text = argument >= 0 && argument < 27 ? binary_ops [ argument ] : nullptr;

			if ( text ) {

				out.text [ n++ ] = L' ';
				out.text [ n++ ] = L'(';

				for ( int32_t k = 0; text [ k ]; k++ )
					out.text [ n++ ] = static_cast < wchar_t > ( text [ k ] );

				out.text [ n++ ] = L')';
				out.text [ n ] = 0;

			}

			break;

		}

		case PY_FORWARD:
		case PY_FORWARD_BRANCH:
			out.labeled = true;
			out.target = after + static_cast < uint64_t > ( argument ) * unit_size;
			out.control = op->kind == PY_FORWARD ? flow::JUMP : flow::BRANCH;
			break;

		case PY_BACKWARD:
		case PY_BACKWARD_BRANCH:
			out.labeled = true;
			out.target = after - static_cast < uint64_t > ( argument ) * 2;
			out.control = op->kind == PY_BACKWARD ? flow::JUMP : flow::BRANCH;
			break;

		case PY_ABSOLUTE:
		case PY_ABSOLUTE_BRANCH:
			out.labeled = true;
			out.target = origin + static_cast < uint64_t > ( argument ) * unit_size;
			out.control = op->kind == PY_ABSOLUTE ? flow::JUMP : flow::BRANCH;
			break;

		case PY_RETURN:
			out.control = flow::RETURN;
			break;

		case PY_RAISE:
			out.control = flow::STOP;
			break;

		default:
			break;

	}

	if ( out.labeled )
		out.text [ 0 ] = 0;

	return true;

}