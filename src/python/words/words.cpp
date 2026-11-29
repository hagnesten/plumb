#include "python/words/words.h"

const wchar_t* const python::word_texts [ ] = {
	L"False", L"None", L"True", L"and", L"as", L"assert", L"break", L"class", L"continue", L"def", L"del", L"elif", L"else",
	L"except", L"finally", L"for", L"from", L"global", L"if", L"import", L"in", L"is", L"lambda", L"nonlocal", L"not", L"or",
	L"pass", L"raise", L"return", L"try", L"while", L"with", L"yield", L"\x01keywords",
	L"print", L"len", L"range", L"enumerate", L"zip", L"map", L"filter", L"sorted", L"reversed", L"min", L"max", L"sum", L"abs",
	L"hex", L"bin", L"oct", L"ord", L"chr", L"isinstance", L"issubclass", L"getattr", L"setattr", L"hasattr", L"delattr", L"iter",
	L"next", L"any", L"all", L"round", L"repr", L"format", L"divmod", L"pow", L"hash", L"id", L"callable", L"super",
	L"staticmethod", L"classmethod", L"property", L"\x01functions",
	L"object", L"int", L"float", L"str", L"bool", L"bytes", L"list", L"tuple", L"dict", L"set", L"type", L"NoneType",
	L"function", L"builtin_function_or_method", L"method", L"generator", L"iterator", L"module", L"slice",
	L"BaseException", L"Exception", L"ArithmeticError", L"ZeroDivisionError", L"OverflowError", L"LookupError", L"KeyError",
	L"IndexError", L"ValueError", L"TypeError", L"AttributeError", L"NameError", L"UnboundLocalError", L"RuntimeError",
	L"NotImplementedError", L"RecursionError", L"StopIteration", L"AssertionError", L"ImportError", L"\x01classes",
	L"split", L"rsplit", L"join", L"strip", L"lstrip", L"rstrip", L"startswith", L"endswith", L"find", L"rfind", L"index",
	L"rindex", L"count", L"replace", L"lower", L"upper", L"isdigit", L"isalpha", L"isalnum", L"isspace", L"isupper", L"islower",
	L"capitalize", L"title", L"swapcase", L"zfill", L"center", L"ljust", L"rjust", L"splitlines", L"encode", L"decode",
	L"partition", L"rpartition", L"append", L"extend", L"insert", L"pop", L"remove", L"sort", L"reverse", L"clear", L"copy",
	L"keys", L"values", L"items", L"get", L"setdefault", L"update", L"popitem", L"fromkeys", L"add", L"discard", L"union",
	L"intersection", L"difference", L"symmetric_difference", L"issubset", L"issuperset", L"isdisjoint", L"bit_length",
	L"to_bytes", L"from_bytes", L"is_integer", L"send", L"args", L"start", L"stop", L"step", L"sep", L"end", L"key", L"default",
	L"maxsplit", L"byteorder", L"signed", L"flush", L"little", L"big", L"setter",
	L"__init__", L"__str__", L"__repr__", L"__len__", L"__eq__", L"__ne__", L"__lt__", L"__le__", L"__gt__", L"__ge__",
	L"__hash__", L"__bool__", L"__getitem__", L"__setitem__", L"__delitem__", L"__contains__", L"__iter__", L"__next__",
	L"__call__", L"__add__", L"__sub__", L"__mul__", L"__truediv__", L"__floordiv__", L"__mod__", L"__pow__", L"__and__",
	L"__or__", L"__xor__", L"__lshift__", L"__rshift__", L"__matmul__", L"__radd__", L"__rsub__", L"__rmul__", L"__neg__",
	L"__pos__", L"__invert__", L"__enter__", L"__exit__", L"__getattr__", L"__name__", L"__class__", L"__main__", L"__cause__",
	L"plumb", L"math", L"sqrt", L"floor", L"ceil", L"trunc", L"gcd", L"isqrt", L"fabs", L"pi", L"e", L"inf", L"nan",
	L".0", L"<lambda>", L"<genexpr>", L"\x01host"
};

static_assert ( sizeof ( python::word_texts ) / sizeof ( python::word_texts [ 0 ] ) == python::W_COUNT_OF_WORDS );

bool python::is_keyword ( int32_t name ) {

	return name >= 0 && name < W_KEYWORDS_END;

}

bool python::is_exception_word ( int32_t name ) {

	return name >= W_BASE_EXCEPTION && name < W_CLASSES_END;

}
