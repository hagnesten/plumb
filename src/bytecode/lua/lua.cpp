#include "bytecode/lua/lua.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

static constexpr uint8_t FA = bytecode::LF_A;
static constexpr uint8_t FAB = bytecode::LF_AB;
static constexpr uint8_t AC = bytecode::LF_AC;
static constexpr uint8_t ABC = bytecode::LF_ABC;
static constexpr uint8_t ABX = bytecode::LF_ABX;
static constexpr uint8_t ASBX = bytecode::LF_ASBX;
static constexpr uint8_t SBX = bytecode::LF_SBX;
static constexpr uint8_t AX = bytecode::LF_AX;
static constexpr uint8_t SJ = bytecode::LF_SJ;
static constexpr uint8_t NO = bytecode::LF_NONE;
static constexpr uint8_t AD = bytecode::LF_AD;
static constexpr uint8_t FAJ = bytecode::LF_AJ;

static constexpr uint8_t NN = bytecode::LU_NONE;
static constexpr uint8_t JU = bytecode::LU_JUMP;
static constexpr uint8_t SK = bytecode::LU_SKIP;
static constexpr uint8_t BO = bytecode::LU_BOOL;
static constexpr uint8_t LO = bytecode::LU_LOOP;
static constexpr uint8_t PR = bytecode::LU_PREP;
static constexpr uint8_t SJU = bytecode::LU_SJUMP;
static constexpr uint8_t BK = bytecode::LU_BACK;
static constexpr uint8_t FP = bytecode::LU_FORPREP;
static constexpr uint8_t TP = bytecode::LU_TFORPREP;
static constexpr uint8_t RE = bytecode::LU_RETURN;
static constexpr uint8_t TA = bytecode::LU_TAIL;
static constexpr uint8_t CA = bytecode::LU_CALL;
static constexpr uint8_t FS = bytecode::LU_FALSESKIP;
static constexpr uint8_t MK = bytecode::LU_MARK;
static constexpr uint8_t CL = bytecode::LU_CLOSURE;

static constexpr uint8_t SB = bytecode::LK_SB;
static constexpr uint8_t SC = bytecode::LK_SC;
static constexpr uint8_t KB = bytecode::LK_KB;
static constexpr uint8_t KC = bytecode::LK_KC;
static constexpr uint8_t RB = bytecode::LK_RKB;
static constexpr uint8_t RC = bytecode::LK_RKC;
static constexpr uint8_t KX = bytecode::LK_KX;
static constexpr uint8_t KF = bytecode::LK_K;

static constexpr uint8_t JS = bytecode::LJ_STR;
static constexpr uint8_t JN = bytecode::LJ_NUM;
static constexpr uint8_t JP = bytecode::LJ_PRI;
static constexpr uint8_t JG = bytecode::LJ_GC;
static constexpr uint8_t JI = bytecode::LJ_SIGNED;
static constexpr uint8_t JC = bytecode::LJ_ON_C;

static const bytecode::lua_op lua51 [ ] = {
	{ "MOVE", FAB, NN, 0 }, { "LOADK", ABX, NN, KX }, { "LOADBOOL", ABC, BO, 0 }, { "LOADNIL", FAB, NN, 0 }, { "GETUPVAL", FAB, NN, 0 }, { "GETGLOBAL", ABX, NN, KX },
	{ "GETTABLE", ABC, NN, RC }, { "SETGLOBAL", ABX, NN, KX }, { "SETUPVAL", FAB, NN, 0 }, { "SETTABLE", ABC, NN, RB | RC }, { "NEWTABLE", ABC, NN, 0 }, { "SELF", ABC, NN, RC },
	{ "ADD", ABC, NN, RB | RC }, { "SUB", ABC, NN, RB | RC }, { "MUL", ABC, NN, RB | RC }, { "DIV", ABC, NN, RB | RC }, { "MOD", ABC, NN, RB | RC }, { "POW", ABC, NN, RB | RC },
	{ "UNM", FAB, NN, 0 }, { "NOT", FAB, NN, 0 }, { "LEN", FAB, NN, 0 }, { "CONCAT", ABC, NN, 0 }, { "JMP", SBX, JU, 0 }, { "EQ", ABC, SK, RB | RC },
	{ "LT", ABC, SK, RB | RC }, { "LE", ABC, SK, RB | RC }, { "TEST", AC, SK, 0 }, { "TESTSET", ABC, SK, 0 }, { "CALL", ABC, CA, 0 }, { "TAILCALL", ABC, TA, 0 },
	{ "RETURN", FAB, RE, 0 }, { "FORLOOP", ASBX, LO, 0 }, { "FORPREP", ASBX, PR, 0 }, { "TFORLOOP", AC, SK, 0 }, { "SETLIST", ABC, NN, 0 }, { "CLOSE", FA, NN, 0 },
	{ "CLOSURE", ABX, CL, 0 }, { "VARARG", FAB, NN, 0 }
	};

static const bytecode::lua_op lua52 [ ] = {
	{ "MOVE", FAB, NN, 0 }, { "LOADK", ABX, NN, KX }, { "LOADKX", FA, NN, 0 }, { "LOADBOOL", ABC, BO, 0 }, { "LOADNIL", FAB, NN, 0 }, { "GETUPVAL", FAB, NN, 0 },
	{ "GETTABUP", ABC, NN, RC }, { "GETTABLE", ABC, NN, RC }, { "SETTABUP", ABC, NN, RB | RC }, { "SETUPVAL", FAB, NN, 0 }, { "SETTABLE", ABC, NN, RB | RC }, { "NEWTABLE", ABC, NN, 0 },
	{ "SELF", ABC, NN, RC }, { "ADD", ABC, NN, RB | RC }, { "SUB", ABC, NN, RB | RC }, { "MUL", ABC, NN, RB | RC }, { "DIV", ABC, NN, RB | RC }, { "MOD", ABC, NN, RB | RC },
	{ "POW", ABC, NN, RB | RC }, { "UNM", FAB, NN, 0 }, { "NOT", FAB, NN, 0 }, { "LEN", FAB, NN, 0 }, { "CONCAT", ABC, NN, 0 }, { "JMP", ASBX, JU, 0 },
	{ "EQ", ABC, SK, RB | RC }, { "LT", ABC, SK, RB | RC }, { "LE", ABC, SK, RB | RC }, { "TEST", AC, SK, 0 }, { "TESTSET", ABC, SK, 0 }, { "CALL", ABC, CA, 0 },
	{ "TAILCALL", ABC, TA, 0 }, { "RETURN", FAB, RE, 0 }, { "FORLOOP", ASBX, LO, 0 }, { "FORPREP", ASBX, PR, 0 }, { "TFORCALL", AC, NN, 0 }, { "TFORLOOP", ASBX, LO, 0 },
	{ "SETLIST", ABC, NN, 0 }, { "CLOSURE", ABX, CL, 0 }, { "VARARG", FAB, NN, 0 }, { "EXTRAARG", AX, NN, 0 }
	};

static const bytecode::lua_op lua53 [ ] = {
	{ "MOVE", FAB, NN, 0 }, { "LOADK", ABX, NN, KX }, { "LOADKX", FA, NN, 0 }, { "LOADBOOL", ABC, BO, 0 }, { "LOADNIL", FAB, NN, 0 }, { "GETUPVAL", FAB, NN, 0 },
	{ "GETTABUP", ABC, NN, RC }, { "GETTABLE", ABC, NN, RC }, { "SETTABUP", ABC, NN, RB | RC }, { "SETUPVAL", FAB, NN, 0 }, { "SETTABLE", ABC, NN, RB | RC }, { "NEWTABLE", ABC, NN, 0 },
	{ "SELF", ABC, NN, RC }, { "ADD", ABC, NN, RB | RC }, { "SUB", ABC, NN, RB | RC }, { "MUL", ABC, NN, RB | RC }, { "MOD", ABC, NN, RB | RC }, { "POW", ABC, NN, RB | RC },
	{ "DIV", ABC, NN, RB | RC }, { "IDIV", ABC, NN, RB | RC }, { "BAND", ABC, NN, RB | RC }, { "BOR", ABC, NN, RB | RC }, { "BXOR", ABC, NN, RB | RC }, { "SHL", ABC, NN, RB | RC },
	{ "SHR", ABC, NN, RB | RC }, { "UNM", FAB, NN, 0 }, { "BNOT", FAB, NN, 0 }, { "NOT", FAB, NN, 0 }, { "LEN", FAB, NN, 0 }, { "CONCAT", ABC, NN, 0 },
	{ "JMP", ASBX, JU, 0 }, { "EQ", ABC, SK, RB | RC }, { "LT", ABC, SK, RB | RC }, { "LE", ABC, SK, RB | RC }, { "TEST", AC, SK, 0 }, { "TESTSET", ABC, SK, 0 },
	{ "CALL", ABC, CA, 0 }, { "TAILCALL", ABC, TA, 0 }, { "RETURN", FAB, RE, 0 }, { "FORLOOP", ASBX, LO, 0 }, { "FORPREP", ASBX, PR, 0 }, { "TFORCALL", AC, NN, 0 },
	{ "TFORLOOP", ASBX, LO, 0 }, { "SETLIST", ABC, NN, 0 }, { "CLOSURE", ABX, CL, 0 }, { "VARARG", FAB, NN, 0 }, { "EXTRAARG", AX, NN, 0 }
	};

static const bytecode::lua_op lua54 [ ] = {
	{ "MOVE", FAB, NN, 0 }, { "LOADI", ASBX, NN, 0 }, { "LOADF", ASBX, NN, 0 }, { "LOADK", ABX, NN, KX }, { "LOADKX", FA, NN, 0 }, { "LOADFALSE", FA, NN, 0 },
	{ "LFALSESKIP", FA, FS, 0 }, { "LOADTRUE", FA, NN, 0 }, { "LOADNIL", FAB, NN, 0 }, { "GETUPVAL", FAB, NN, 0 }, { "SETUPVAL", FAB, NN, 0 }, { "GETTABUP", ABC, NN, KC },
	{ "GETTABLE", ABC, NN, 0 }, { "GETI", ABC, NN, 0 }, { "GETFIELD", ABC, NN, KC }, { "SETTABUP", ABC, NN, KB | RC | KF }, { "SETTABLE", ABC, NN, RC | KF }, { "SETI", ABC, NN, RC | KF },
	{ "SETFIELD", ABC, NN, KB | RC | KF }, { "NEWTABLE", ABC, NN, KF }, { "SELF", ABC, NN, RC | KF }, { "ADDI", ABC, NN, SC }, { "ADDK", ABC, NN, KC }, { "SUBK", ABC, NN, KC },
	{ "MULK", ABC, NN, KC }, { "MODK", ABC, NN, KC }, { "POWK", ABC, NN, KC }, { "DIVK", ABC, NN, KC }, { "IDIVK", ABC, NN, KC }, { "BANDK", ABC, NN, KC },
	{ "BORK", ABC, NN, KC }, { "BXORK", ABC, NN, KC }, { "SHRI", ABC, NN, SC }, { "SHLI", ABC, NN, SC }, { "ADD", ABC, NN, 0 }, { "SUB", ABC, NN, 0 },
	{ "MUL", ABC, NN, 0 }, { "MOD", ABC, NN, 0 }, { "POW", ABC, NN, 0 }, { "DIV", ABC, NN, 0 }, { "IDIV", ABC, NN, 0 }, { "BAND", ABC, NN, 0 },
	{ "BOR", ABC, NN, 0 }, { "BXOR", ABC, NN, 0 }, { "SHL", ABC, NN, 0 }, { "SHR", ABC, NN, 0 }, { "MMBIN", ABC, NN, 0 }, { "MMBINI", ABC, NN, SB | KF },
	{ "MMBINK", ABC, NN, KB | KF }, { "UNM", FAB, NN, 0 }, { "BNOT", FAB, NN, 0 }, { "NOT", FAB, NN, 0 }, { "LEN", FAB, NN, 0 }, { "CONCAT", FAB, NN, 0 },
	{ "CLOSE", FA, NN, 0 }, { "TBC", FA, NN, 0 }, { "JMP", SJ, SJU, 0 }, { "EQ", FAB, SK, KF }, { "LT", FAB, SK, KF }, { "LE", FAB, SK, KF },
	{ "EQK", FAB, SK, KB | KF }, { "EQI", FAB, SK, SB | KF }, { "LTI", FAB, SK, SB | KF }, { "LEI", FAB, SK, SB | KF }, { "GTI", FAB, SK, SB | KF }, { "GEI", FAB, SK, SB | KF },
	{ "TEST", FA, SK, KF }, { "TESTSET", FAB, SK, KF }, { "CALL", ABC, CA, 0 }, { "TAILCALL", ABC, TA, KF }, { "RETURN", ABC, RE, KF }, { "RETURN0", NO, RE, 0 },
	{ "RETURN1", FA, RE, 0 }, { "FORLOOP", ABX, BK, 0 }, { "FORPREP", ABX, FP, 0 }, { "TFORPREP", ABX, TP, 0 }, { "TFORCALL", AC, NN, 0 }, { "TFORLOOP", ABX, BK, 0 },
	{ "SETLIST", ABC, NN, KF }, { "CLOSURE", ABX, CL, 0 }, { "VARARG", AC, NN, 0 }, { "VARARGPREP", FA, NN, 0 }, { "EXTRAARG", AX, NN, 0 }
	};

static const bytecode::lua_op luajit20 [ ] = {
	{ "ISLT", AD, SK, 0 }, { "ISGE", AD, SK, 0 }, { "ISLE", AD, SK, 0 }, { "ISGT", AD, SK, 0 }, { "ISEQV", AD, SK, 0 }, { "ISNEV", AD, SK, 0 },
	{ "ISEQS", AD, SK, JS }, { "ISNES", AD, SK, JS }, { "ISEQN", AD, SK, JN }, { "ISNEN", AD, SK, JN }, { "ISEQP", AD, SK, JP }, { "ISNEP", AD, SK, JP },
	{ "ISTC", AD, SK, 0 }, { "ISFC", AD, SK, 0 }, { "IST", AD, SK, 0 }, { "ISF", AD, SK, 0 }, { "ISTYPE", AD, NN, 0 }, { "ISNUM", AD, NN, 0 },
	{ "MOV", AD, NN, 0 }, { "NOT", AD, NN, 0 }, { "UNM", AD, NN, 0 }, { "LEN", AD, NN, 0 }, { "ADDVN", ABC, NN, JN | JC }, { "SUBVN", ABC, NN, JN | JC },
	{ "MULVN", ABC, NN, JN | JC }, { "DIVVN", ABC, NN, JN | JC }, { "MODVN", ABC, NN, JN | JC }, { "ADDNV", ABC, NN, JN | JC }, { "SUBNV", ABC, NN, JN | JC }, { "MULNV", ABC, NN, JN | JC },
	{ "DIVNV", ABC, NN, JN | JC }, { "MODNV", ABC, NN, JN | JC }, { "ADDVV", ABC, NN, 0 }, { "SUBVV", ABC, NN, 0 }, { "MULVV", ABC, NN, 0 }, { "DIVVV", ABC, NN, 0 },
	{ "MODVV", ABC, NN, 0 }, { "POW", ABC, NN, 0 }, { "CAT", ABC, NN, 0 }, { "KSTR", AD, NN, JS }, { "KCDATA", AD, NN, JG }, { "KSHORT", AD, NN, JI },
	{ "KNUM", AD, NN, JN }, { "KPRI", AD, NN, JP }, { "KNIL", AD, NN, 0 }, { "UGET", AD, NN, 0 }, { "USETV", AD, NN, 0 }, { "USETS", AD, NN, JS },
	{ "USETN", AD, NN, JN }, { "USETP", AD, NN, JP }, { "UCLO", FAJ, JU, 0 }, { "FNEW", AD, CL, 0 }, { "TNEW", AD, NN, 0 }, { "TDUP", AD, NN, JG },
	{ "GGET", AD, NN, JS }, { "GSET", AD, NN, JS }, { "TGETV", ABC, NN, 0 }, { "TGETS", ABC, NN, JS | JC }, { "TGETB", ABC, NN, 0 }, { "TGETR", ABC, NN, 0 },
	{ "TSETV", ABC, NN, 0 }, { "TSETS", ABC, NN, JS | JC }, { "TSETB", ABC, NN, 0 }, { "TSETM", AD, NN, JN }, { "TSETR", ABC, NN, 0 }, { "CALLM", ABC, CA, 0 },
	{ "CALL", ABC, CA, 0 }, { "CALLMT", AD, TA, 0 }, { "CALLT", AD, TA, 0 }, { "ITERC", ABC, CA, 0 }, { "ITERN", ABC, CA, 0 }, { "VARG", ABC, NN, 0 },
	{ "ISNEXT", FAJ, JU, 0 }, { "RETM", AD, RE, 0 }, { "RET", AD, RE, 0 }, { "RET0", AD, RE, 0 }, { "RET1", AD, RE, 0 }, { "FORI", FAJ, LO, 0 },
	{ "JFORI", FAJ, LO, 0 }, { "FORL", FAJ, LO, 0 }, { "IFORL", FAJ, LO, 0 }, { "JFORL", AD, LO, 0 }, { "ITERL", FAJ, LO, 0 }, { "IITERL", FAJ, LO, 0 },
	{ "JITERL", AD, NN, 0 }, { "LOOP", FAJ, MK, 0 }, { "ILOOP", FAJ, MK, 0 }, { "JLOOP", AD, NN, 0 }, { "JMP", FAJ, JU, 0 }, { "FUNCF", AD, NN, 0 },
	{ "IFUNCF", AD, NN, 0 }, { "JFUNCF", AD, NN, 0 }, { "FUNCV", AD, NN, 0 }, { "IFUNCV", AD, NN, 0 }, { "JFUNCV", AD, NN, 0 }, { "FUNCC", AD, NN, 0 },
	{ "FUNCCW", AD, NN, 0 }
	};

static bool jit_skipped ( int32_t minor, int32_t index ) {

	if ( minor >= 2 )
		return false;

	return index == 16 || index == 17 || index == 59 || index == 64;

}

const bytecode::lua_op* bytecode::lua_table ( loader::script_kind kind, int32_t minor, int32_t& count ) {

	switch ( kind ) {

		case loader::script_kind::lua51: count = static_cast < int32_t > ( sizeof ( lua51 ) / sizeof ( lua51 [ 0 ] ) ); return lua51;
		case loader::script_kind::lua52: count = static_cast < int32_t > ( sizeof ( lua52 ) / sizeof ( lua52 [ 0 ] ) ); return lua52;
		case loader::script_kind::lua53: count = static_cast < int32_t > ( sizeof ( lua53 ) / sizeof ( lua53 [ 0 ] ) ); return lua53;
		case loader::script_kind::lua54: count = static_cast < int32_t > ( sizeof ( lua54 ) / sizeof ( lua54 [ 0 ] ) ); return lua54;
		case loader::script_kind::luajit: count = static_cast < int32_t > ( sizeof ( luajit20 ) / sizeof ( luajit20 [ 0 ] ) ) - ( minor >= 2 ? 0 : 4 ); return luajit20;
		default: count = 0; return nullptr;

	}

}

void bytecode::lua_append ( instruction& out, const wchar_t* text ) {

	int32_t n = 0;

	while ( out.text [ n ] )
		n++;

	for ( int32_t k = 0; text [ k ] && n < 190; k++ )
		out.text [ n++ ] = text [ k ];

	out.text [ n ] = 0;

}

void bytecode::lua_value ( instruction& out, int64_t value ) {

	wchar_t digits [ 24 ];
	int32_t d = 0;
	uint64_t magnitude = value < 0 ? static_cast < uint64_t > ( -( value + 1 ) ) + 1 : static_cast < uint64_t > ( value );

	do {

		digits [ d++ ] = static_cast < wchar_t > ( L'0' + magnitude % 10 );
		magnitude /= 10;

	} while ( magnitude && d < 21 );

	wchar_t text [ 24 ];
	int32_t n = 0;

	if ( value < 0 )
		text [ n++ ] = L'-';

	while ( d )
		text [ n++ ] = digits [ --d ];

	text [ n ] = 0;
	lua_append ( out, text );

}

void bytecode::lua_constant ( instruction& out, const base::list < base::text >& list, int64_t index ) {

	if ( index < 0 || index >= list.count ( ) )
		return;

	lua_append ( out, L" (" );
	lua_append ( out, list [ static_cast < size_t > ( index ) ].get ( ) );
	lua_append ( out, L")" );

}

static int64_t jit_gc ( const base::list < base::text >& list, int64_t index ) {

	return list.count ( ) - 1 - index;

}

static int32_t jit_index ( int32_t minor, uint32_t code ) {

	if ( minor >= 2 )
		return code < 97 ? static_cast < int32_t > ( code ) : -1;

	int32_t shifted = 0;

	for ( int32_t i = 0; i < 97; i++ ) {

		if ( jit_skipped ( minor, i ) )
			continue;

		if ( shifted == static_cast < int32_t > ( code ) )
			return i;

		shifted++;

	}

	return -1;

}

void bytecode::lua_closure ( instruction& out, const loader::script_image& image, const loader::script_function& item, int64_t slot ) {

	if ( slot < 0 || slot >= item.children.count ( ) )
		return;

	int32_t child = item.children [ static_cast < size_t > ( slot ) ];

	if ( child < 0 || child >= image.functions.count ( ) )
		return;

	lua_append ( out, L" (" );
	lua_append ( out, image.functions [ static_cast < size_t > ( child ) ].name.get ( ) );
	lua_append ( out, L")" );

}

static bool jit_decode ( const loader::script_image& image, const loader::script_function& item, const bytecode::lua_op* table, int32_t minor, uint32_t word, uint64_t address, bytecode::instruction& out ) {

	int32_t index = jit_index ( minor, word & 0xFF );

	if ( index < 0 ) {

		out.name = "<unknown>";

		return true;

	}

	const bytecode::lua_op& op = table [ index ];
	int64_t a = ( word >> 8 ) & 0xFF;
	int64_t c = ( word >> 16 ) & 0xFF;
	int64_t b = word >> 24;
	int64_t d = word >> 16;

	out.name = op.name;
	out.has_operand = true;
	bytecode::lua_value ( out, a );

	if ( op.format == bytecode::LF_ABC ) {

		bytecode::lua_append ( out, L", " );
		bytecode::lua_value ( out, b );
		bytecode::lua_append ( out, L", " );
		bytecode::lua_value ( out, c );

	} else if ( op.format == bytecode::LF_AD ) {

		bytecode::lua_append ( out, L", " );
		bytecode::lua_value ( out, ( op.flags & bytecode::LJ_SIGNED ) ? static_cast < int16_t > ( d ) : d );

	}

	int64_t operand = ( op.flags & bytecode::LJ_ON_C ) ? c : d;

	if ( op.flags & bytecode::LJ_STR )
		bytecode::lua_constant ( out, item.constants, jit_gc ( item.constants, operand ) );
	else if ( op.flags & bytecode::LJ_GC )
		bytecode::lua_constant ( out, item.constants, jit_gc ( item.constants, operand ) );
	else if ( op.flags & bytecode::LJ_NUM )
		bytecode::lua_constant ( out, item.cells, operand );
	else if ( op.flags & bytecode::LJ_PRI )
		bytecode::lua_append ( out, operand == 0 ? L" (nil)" : ( operand == 1 ? L" (false)" : L" (true)" ) );

	if ( op.kind == bytecode::LU_CLOSURE )
		bytecode::lua_closure ( out, image, item, jit_gc ( item.constants, d ) );

	uint64_t next = address + 4;

	if ( op.format == bytecode::LF_AJ ) {

		out.target = next + static_cast < uint64_t > ( ( d - 0x8000 ) * 4 );
		out.labeled = true;

	}

	switch ( op.kind ) {

		case bytecode::LU_SKIP:
			out.target = next + 4;
			out.control = bytecode::flow::BRANCH;
			break;

		case bytecode::LU_JUMP:
			out.control = bytecode::flow::JUMP;
			break;

		case bytecode::LU_LOOP:
			out.control = out.labeled ? bytecode::flow::BRANCH : bytecode::flow::NONE;
			break;

		case bytecode::LU_RETURN:
		case bytecode::LU_TAIL:
			out.control = bytecode::flow::RETURN;
			break;

		case bytecode::LU_CALL:
			out.control = bytecode::flow::CALL;
			break;

		default:
			break;

	}

	if ( out.labeled ) {

		out.text [ 0 ] = 0;
		bytecode::lua_value ( out, a );
		bytecode::lua_append ( out, L"," );

	}

	return true;

}

bool bytecode::lua_decode ( const loader::script_image& image, const uint8_t* data, uint64_t size, int32_t function, uint64_t address, instruction& out ) {

	out = instruction ( );

	if ( function < 0 || function >= image.functions.count ( ) )
		return false;

	const loader::script_function& item = image.functions [ static_cast < size_t > ( function ) ];

	if ( address < item.address || address + 4 > item.address + item.size || address + 4 > size || ( ( address - item.address ) & 3 ) )
		return false;

	uint32_t word = lua_word ( image, data + address );
	int32_t count = 0;
	const lua_op* table = lua_table ( image.kind, image.minor, count );

	out.length = 4;
	out.argument = word;

	if ( !table )
		return false;

	if ( image.kind == loader::script_kind::luajit ) {

		out.opcode = word & 0xFF;

		return jit_decode ( image, item, table, image.minor, word, address, out );

	}

	bool v54 = image.kind == loader::script_kind::lua54;
	lua_fields fields;

	lua_split ( image, word, fields );
	out.opcode = fields.code;

	if ( static_cast < int32_t > ( fields.code ) >= count ) {

		out.name = "<unknown>";

		return true;

	}

	const lua_op& op = table [ fields.code ];
	int64_t a = fields.a;
	bool k = fields.k;
	int64_t b = fields.b;
	int64_t c = fields.c;
	int64_t bx = fields.bx;
	int64_t sbx = fields.sbx;
	int64_t ax = fields.ax;
	int64_t sj = fields.sj;
	uint64_t next = address + 4;

	out.name = op.name;
	out.has_operand = op.format != LF_NONE;

	auto put_b = [ & ] ( ) {

		lua_append ( out, L", " );

		if ( op.flags & LK_SB )
			lua_value ( out, b - 127 );
		else if ( !v54 && ( op.flags & LK_RKB ) && b >= 256 ) {

			lua_append ( out, L"K" );
			lua_value ( out, b - 256 );

		} else
			lua_value ( out, b );

	};

	auto put_c = [ & ] ( ) {

		lua_append ( out, L", " );

		if ( op.flags & LK_SC )
			lua_value ( out, c - 127 );
		else if ( !v54 && ( op.flags & LK_RKC ) && c >= 256 ) {

			lua_append ( out, L"K" );
			lua_value ( out, c - 256 );

		} else if ( v54 && ( op.flags & LK_RKC ) && k ) {

			lua_append ( out, L"K" );
			lua_value ( out, c );

		} else
			lua_value ( out, c );

	};

	switch ( op.format ) {

		case LF_A: lua_value ( out, a ); break;
		case LF_AB: lua_value ( out, a ); put_b ( ); break;
		case LF_AC: lua_value ( out, a ); put_c ( ); break;
		case LF_ABC: lua_value ( out, a ); put_b ( ); put_c ( ); break;
		case LF_ABX: lua_value ( out, a ); lua_append ( out, L", " ); lua_value ( out, bx ); break;
		case LF_ASBX: lua_value ( out, a ); lua_append ( out, L", " ); lua_value ( out, sbx ); break;
		case LF_SBX: lua_value ( out, sbx ); break;
		case LF_AX: lua_value ( out, ax ); break;
		case LF_SJ: lua_value ( out, sj ); break;
		default: break;

	}

	if ( ( op.flags & LK_K ) && k && !( op.flags & LK_RKC ) )
		lua_append ( out, L", k" );

	if ( op.flags & LK_KX )
		lua_constant ( out, item.constants, bx );

	if ( op.kind == LU_CLOSURE )
		lua_closure ( out, image, item, bx );

	if ( op.flags & LK_KB )
		lua_constant ( out, item.constants, b );

	if ( ( op.flags & LK_KC ) || ( v54 && ( op.flags & LK_RKC ) && k ) )
		lua_constant ( out, item.constants, c );

	if ( !v54 && ( op.flags & LK_RKB ) && b >= 256 )
		lua_constant ( out, item.constants, b - 256 );

	if ( !v54 && ( op.flags & LK_RKC ) && c >= 256 )
		lua_constant ( out, item.constants, c - 256 );

	bool keep = false;

	switch ( op.kind ) {

		case LU_JUMP:
		case LU_PREP:
			out.target = next + static_cast < uint64_t > ( sbx * 4 );
			out.labeled = true;
			out.control = flow::JUMP;
			keep = op.format == LF_ASBX;
			break;

		case LU_LOOP:
			out.target = next + static_cast < uint64_t > ( sbx * 4 );
			out.labeled = true;
			out.control = flow::BRANCH;
			keep = true;
			break;

		case LU_SJUMP:
			out.target = next + static_cast < uint64_t > ( sj * 4 );
			out.labeled = true;
			out.control = flow::JUMP;
			break;

		case LU_BACK:
			out.target = next - static_cast < uint64_t > ( bx * 4 );
			out.labeled = true;
			out.control = flow::BRANCH;
			keep = true;
			break;

		case LU_FORPREP:
			out.target = next + static_cast < uint64_t > ( ( bx + 1 ) * 4 );
			out.labeled = true;
			out.control = flow::BRANCH;
			keep = true;
			break;

		case LU_TFORPREP:
			out.target = next + static_cast < uint64_t > ( bx * 4 );
			out.labeled = true;
			out.control = flow::JUMP;
			keep = true;
			break;

		case LU_SKIP:
			out.target = next + 4;
			out.control = flow::BRANCH;
			break;

		case LU_BOOL:

			if ( c ) {

				out.target = next + 4;
				out.control = flow::JUMP;

			}

			break;

		case LU_FALSESKIP:
			out.target = next + 4;
			out.control = flow::JUMP;
			break;

		case LU_RETURN:
		case LU_TAIL:
			out.control = flow::RETURN;
			break;

		case LU_CALL:
			out.control = flow::CALL;
			break;

		default:
			break;

	}

	if ( out.labeled ) {

		out.text [ 0 ] = 0;

		if ( keep ) {

			lua_value ( out, a );
			lua_append ( out, L"," );

		}

	}

	return true;

}

uint32_t bytecode::lua_word ( const loader::script_image& image, const uint8_t* at ) {

	if ( image.big )
		return ( static_cast < uint32_t > ( at [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 8 ) | at [ 3 ];

	return ( static_cast < uint32_t > ( at [ 3 ] ) << 24 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | at [ 0 ];

}

void bytecode::lua_split ( const loader::script_image& image, uint32_t word, lua_fields& out ) {

	out = lua_fields ( );

	if ( image.kind == loader::script_kind::luajit ) {

		out.code = word & 0xFF;
		out.a = ( word >> 8 ) & 0xFF;
		out.c = ( word >> 16 ) & 0xFF;
		out.b = word >> 24;
		out.bx = word >> 16;

		return;

	}

	bool v54 = image.kind == loader::script_kind::lua54;

	out.code = v54 ? word & 0x7F : word & 0x3F;
	out.a = v54 ? ( word >> 7 ) & 0xFF : ( word >> 6 ) & 0xFF;
	out.k = v54 && ( ( word >> 15 ) & 1 );
	out.b = v54 ? ( word >> 16 ) & 0xFF : ( word >> 23 ) & 0x1FF;
	out.c = v54 ? ( word >> 24 ) & 0xFF : ( word >> 14 ) & 0x1FF;
	out.bx = v54 ? word >> 15 : word >> 14;
	out.sbx = out.bx - ( v54 ? 65535 : 131071 );
	out.ax = v54 ? word >> 7 : word >> 6;
	out.sj = v54 ? static_cast < int64_t > ( word >> 7 ) - 16777215 : 0;

}

const bytecode::lua_op* bytecode::lua_find ( const loader::script_image& image, uint32_t word, lua_fields& fields ) {

	int32_t count = 0;
	const lua_op* table = lua_table ( image.kind, image.minor, count );

	lua_split ( image, word, fields );

	if ( !table )
		return nullptr;

	int32_t index = image.kind == loader::script_kind::luajit ? jit_index ( image.minor, fields.code ) : static_cast < int32_t > ( fields.code );

	return index >= 0 && index < ( image.kind == loader::script_kind::luajit ? 97 : count ) ? &table [ index ] : nullptr;

}

bool bytecode::lua_stored_name ( const loader::script_image& image, const loader::script_function& item, uint32_t word, int64_t value, base::text& out ) {

	lua_fields fields;
	const lua_op* op = lua_find ( image, word, fields );

	if ( !op )
		return false;

	bool v54 = image.kind == loader::script_kind::lua54;
	bool jit = image.kind == loader::script_kind::luajit;
	int64_t index = -1;

	if ( base::same_text ( op->name, "SETGLOBAL" ) && fields.a == value )
		index = fields.bx;
	else if ( !jit && v54 && ( base::same_text ( op->name, "SETTABUP" ) || base::same_text ( op->name, "SETFIELD" ) ) && !fields.k && fields.c == value )
		index = fields.b;
	else if ( !jit && !v54 && ( base::same_text ( op->name, "SETTABUP" ) || base::same_text ( op->name, "SETTABLE" ) ) && fields.b >= 256 && fields.c == value )
		index = fields.b - 256;
	else if ( jit && base::same_text ( op->name, "GSET" ) && fields.a == value )
		index = jit_gc ( item.constants, fields.bx );
	else if ( jit && base::same_text ( op->name, "TSETS" ) && fields.a == value )
		index = jit_gc ( item.constants, fields.c );

	if ( index < 0 || index >= item.constants.count ( ) )
		return false;

	const wchar_t* text = item.constants [ static_cast < size_t > ( index ) ].get ( );
	int32_t length = 0;

	while ( text [ length ] )
		length++;

	if ( length < 3 || text [ 0 ] != L'"' || text [ length - 1 ] != L'"' || length > 120 )
		return false;

	wchar_t name [ 128 ];

	for ( int32_t i = 1; i < length - 1; i++ )
		name [ i - 1 ] = text [ i ];

	name [ length - 2 ] = 0;
	out.set ( name );

	return true;

}

void bytecode::lua_name_functions ( loader::script_image& image, const uint8_t* data, uint64_t size ) {

	bool jit = image.kind == loader::script_kind::luajit;

	for ( int32_t f = 0; f < image.functions.count ( ); f++ ) {

		const loader::script_function& item = image.functions [ static_cast < size_t > ( f ) ];

		for ( uint64_t at = item.address; at + 8 <= item.address + item.size && at + 8 <= size; at += 4 ) {

			lua_fields fields;
			const lua_op* op = lua_find ( image, lua_word ( image, data + at ), fields );

			if ( !op || op->kind != LU_CLOSURE )
				continue;

			int64_t slot = jit ? jit_gc ( item.constants, fields.bx ) : fields.bx;

			if ( slot < 0 || slot >= item.children.count ( ) )
				continue;

			int32_t child = item.children [ static_cast < size_t > ( slot ) ];
			base::text name;

			if ( child < 0 || child >= image.functions.count ( ) || !lua_stored_name ( image, item, lua_word ( image, data + at + 4 ), fields.a, name ) )
				continue;

			bool taken = false;

			for ( const loader::script_function& other : image.functions )
				taken = taken || base::same_text ( other.name.get ( ), name.get ( ) );

			base::writer title;

			title.add ( name.get ( ) );

			if ( taken )
				title.add ( L"_" ).number ( child );

			image.functions [ static_cast < size_t > ( child ) ].name.set ( title.text ( ) );

		}

	}

}