#include "decompiler/lift/arm64/neon/arm64_neon.h"
#include "decompiler/lift/arm64/vectors/arm64_vectors.h"
#include "decompiler/lift/arm64/effects/arm64_effects.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const decompiler::a64_class_entry decompiler::a64_classes [ ] = {
	{ "add", a64_int_any }, { "sub", a64_int_any }, { "mul", a64_int_any }, { "mla", a64_int_any }, { "mls", a64_int_any },
	{ "and", a64_int_any }, { "orr", a64_int_any }, { "eor", a64_int_any }, { "bic", a64_int_any }, { "orn", a64_int_any },
	{ "not", a64_int_any }, { "mvn", a64_int_any }, { "cmeq", a64_mask_any }, { "cmtst", a64_mask_any }, { "cmgt", a64_mask },
	{ "cmge", a64_mask }, { "cmhi", a64_mask }, { "cmhs", a64_mask }, { "cmlt", a64_mask }, { "cmle", a64_mask },
	{ "fcmeq", a64_mask }, { "fcmgt", a64_mask }, { "fcmge", a64_mask }, { "addv", a64_scalar_any }, { "smaxv", a64_scalar },
	{ "sminv", a64_scalar }, { "umaxv", a64_scalar }, { "uminv", a64_scalar }, { "uaddlv", a64_scalar }, { "saddlv", a64_scalar },
	{ "fmaxv", a64_scalar }, { "fminv", a64_scalar }, { "fminnmv", a64_scalar }, { "fmaxnmv", a64_scalar }, { "addp", a64_int_any },
	{ "cnt", a64_int_any }, { "rev64", a64_any }, { "rev32", a64_any }, { "rev16", a64_any }, { "ext", a64_any },
	{ "zip1", a64_any }, { "zip2", a64_any }, { "uzp1", a64_any }, { "uzp2", a64_any }, { "trn1", a64_any },
	{ "trn2", a64_any }, { "tbl", a64_int_any }, { "bsl", a64_any }, { "bit", a64_any }, { "bif", a64_any },
	{ "dup", a64_dup }, { "movi", a64_dup }, { "mvni", a64_dup }, { "shl", a64_int_any }, { "xtn", a64_narrow },
	{ "shrn", a64_narrow }, { "sqxtn", a64_narrow }, { "uqxtn", a64_narrow }, { "uxtl", a64_wide }, { "sxtl", a64_wide },
	{ "uxtl2", a64_wide }, { "sxtl2", a64_wide }, { "ushll", a64_wide }, { "sshll", a64_wide }, { "umull", a64_wide },
	{ "smull", a64_wide }, { "umull2", a64_wide }, { "smull2", a64_wide }, { "uaddl", a64_wide }, { "saddl", a64_wide },
	{ "umlal", a64_wide_acc }, { "smlal", a64_wide_acc }, { "uaddw", a64_wide_add }, { "saddw", a64_wide_add }, { "uaddlp", a64_pair_long },
	{ "saddlp", a64_pair_long }, { "uadalp", a64_pair_acc }, { "sadalp", a64_pair_acc }, { "scvtf", a64_to_float }, { "ucvtf", a64_to_float },
	{ "fcvtzs", a64_to_signed }, { "fcvtzu", a64_to_unsigned }, { "fcvtl", a64_to_double }, { "ins", a64_lane_set }, { "umov", a64_lane_get },
	{ "smov", a64_lane_get }, { "mov", a64_lane_get }, { "fmov", a64_lane_get },
};

const int32_t decompiler::a64_class_count = static_cast < int32_t > ( sizeof ( a64_classes ) / sizeof ( a64_classes [ 0 ] ) );

const wchar_t* const decompiler::a64_flavor_letters [ 4 ] = { L"s", L"u", L"f", L"p" };

const wchar_t* const decompiler::a64_flavor_words [ 4 ] = { L"int", L"uint", L"float", L"poly" };

wchar_t decompiler::a64_memory_names [ arm64_memory_count ] [ 40 ] = { };

int32_t decompiler::a64_memory_id ( int32_t op, int32_t count, int32_t flavor, int32_t shape ) {

	if ( op < 0 || op >= arm64_memory_ops || count < 1 || count > 4 || flavor < 0 || flavor > 3 || shape < 0 || shape > 15 )
		return -1;

	return arm64_memory_base + ( ( op * 4 + count - 1 ) * 4 + flavor ) * 16 + shape;

}

bool decompiler::a64_memory_parts ( int32_t id, int32_t& op, int32_t& count, int32_t& flavor, int32_t& shape ) {

	if ( !arm64_memory_intrinsic ( id ) )
		return false;

	int32_t offset = id - arm64_memory_base;

	shape = offset % 16;
	flavor = ( offset / 16 ) % 4;
	count = ( offset / 64 ) % 4 + 1;
	op = offset / 256;

	return true;

}

bool decompiler::arm64_memory_intrinsic ( int32_t id ) {

	return id >= arm64_memory_base && id < arm64_memory_base + arm64_memory_count;

}

const wchar_t* decompiler::arm64_memory_name ( int32_t id ) {

	int32_t op = 0;
	int32_t count = 0;
	int32_t flavor = 0;
	int32_t shape = 0;

	if ( !a64_memory_parts ( id, op, count, flavor, shape ) )
		return L"__neon";

	wchar_t* text = a64_memory_names [ id - arm64_memory_base ];

	if ( text [ 0 ] )
		return text;

	const wchar_t* const heads [ arm64_memory_ops ] = { L"vld", L"vld", L"vld", L"vst", L"vst", L"__neon_member", L"__neon_pack", L"__neon_load", L"__neon_store", L"__PAIR128__", L"__neon_high", L"__neon_cast", L"__hfa", L"__hfa_field", L"__neon_zero" };
	int32_t n = 0;

	for ( const wchar_t* part = heads [ op ]; *part && n < 38; part++ )
		text [ n++ ] = *part;

	if ( op <= a64_op_store_lane ) {

		const wchar_t* tail = op == a64_op_load_dup ? L"_dup" : ( op == a64_op_load_lane || op == a64_op_store_lane ? L"_lane" : L"" );

		text [ n++ ] = static_cast < wchar_t > ( L'0' + count );

		if ( shape < 8 && ( shape & 1 ) )
			text [ n++ ] = L'q';

		for ( ; *tail && n < 38; tail++ )
			text [ n++ ] = *tail;

		if ( shape < 8 ) {

			text [ n++ ] = L'_';
			a64_suffix ( flavor, shape, text, n, 38 );

		}

	}

	text [ n ] = 0;

	return text;

}

int32_t decompiler::a64_shape_of ( arm64::layout form ) {

	switch ( form ) {

		case arm64::layout::B8: return 0;
		case arm64::layout::B16: return 1;
		case arm64::layout::H4: return 2;
		case arm64::layout::H8: return 3;
		case arm64::layout::S2: return 4;
		case arm64::layout::S4: return 5;
		case arm64::layout::D1: return 6;
		case arm64::layout::D2: return 7;
		default: return -1;

	}

}

int32_t decompiler::a64_element_shape ( arm64::bank size, bool q ) {

	int32_t width = size == arm64::bank::B ? 0 : ( size == arm64::bank::H ? 1 : ( size == arm64::bank::S ? 2 : 3 ) );

	return width * 2 + ( q ? 1 : 0 );

}

int32_t decompiler::a64_code ( int32_t flavor, int32_t shape, int32_t count ) {

	if ( flavor < 0 || flavor > 3 || shape < 0 || shape > 7 || count < 1 || count > 4 )
		return 0;

	if ( flavor == 2 && ( shape >> 1 ) == 0 )
		flavor = 1;

	if ( flavor == 3 && ( shape >> 1 ) == 2 )
		flavor = 1;

	return 1 + ( ( count - 1 ) * 4 + flavor ) * 8 + shape;

}

int32_t decompiler::a64_code_flavor ( int32_t code ) {

	return code > 0 ? ( ( code - 1 ) / 8 ) % 4 : -1;

}

int32_t decompiler::a64_code_shape ( int32_t code ) {

	return code > 0 ? ( code - 1 ) % 8 : -1;

}

int32_t decompiler::a64_code_count ( int32_t code ) {

	return code > 0 ? ( code - 1 ) / 32 + 1 : 0;

}

int32_t decompiler::a64_code_bytes ( int32_t code ) {

	return code > 0 ? ( ( a64_code_shape ( code ) & 1 ) ? 16 : 8 ) * a64_code_count ( code ) : 0;

}

void decompiler::a64_suffix ( int32_t flavor, int32_t shape, wchar_t* out, int32_t& n, int32_t room ) {

	const wchar_t* const widths [ 4 ] = { L"8", L"16", L"32", L"64" };
	int32_t width = ( shape >> 1 ) & 3;

	if ( flavor == 2 && width == 0 )
		flavor = 1;

	for ( const wchar_t* part = a64_flavor_letters [ flavor & 3 ]; *part && n < room; part++ )
		out [ n++ ] = *part;

	for ( const wchar_t* part = widths [ width ]; *part && n < room; part++ )
		out [ n++ ] = *part;

}

void decompiler::a64_code_text ( int32_t code, wchar_t* out, int32_t room ) {

	int32_t n = 0;

	if ( code <= 0 || room < 24 ) {

		if ( room > 0 )
			out [ 0 ] = 0;

		return;

	}

	int32_t flavor = a64_code_flavor ( code );
	int32_t shape = a64_code_shape ( code );
	int32_t count = a64_code_count ( code );
	int32_t bits = 8 << ( shape >> 1 );
	int32_t lanes = ( ( shape & 1 ) ? 128 : 64 ) / bits;
	base::writer text;

	text.add ( a64_flavor_words [ flavor ] ).number ( bits ).add ( L"x" ).number ( lanes );

	if ( count > 1 )
		text.add ( L"x" ).number ( count );

	text.add ( L"_t" );

	for ( const wchar_t* part = text.text ( ); *part && n < room - 1; part++ )
		out [ n++ ] = *part;

	out [ n ] = 0;

}

int32_t decompiler::a64_code_parse ( const wchar_t* text ) {

	if ( !text || !text [ 0 ] || !( text [ 0 ] == L'i' || text [ 0 ] == L'u' || text [ 0 ] == L'f' || text [ 0 ] == L'p' ) )
		return 0;

	wchar_t name [ 32 ];

	for ( int32_t code = 1; code <= 128; code++ ) {

		a64_code_text ( code, name, 32 );

		if ( name [ 0 ] && base::same_text ( name, text ) )
			return code;

	}

	return 0;

}

int32_t decompiler::a64_vector_class ( const char* mnemonic ) {

	for ( int32_t i = 0; i < a64_class_count; i++ ) {

		const char* a = a64_classes [ i ].mnemonic;
		const char* b = mnemonic;

		while ( *a && *a == *b ) {

			a++;
			b++;

		}

		if ( !*a && !*b )
			return a64_classes [ i ].kind;

	}

	return a64_same;

}

bool decompiler::a64_high_base ( const wchar_t* text ) {

	int32_t n = 0;

	while ( text [ n ] )
		n++;

	return n >= 5 && text [ n - 5 ] == L'_' && text [ n - 4 ] == L'h' && text [ n - 3 ] == L'i' && text [ n - 2 ] == L'g' && text [ n - 1 ] == L'h';

}

bool decompiler::a64_zero_base ( const wchar_t* text ) {

	int32_t n = 0;

	while ( text [ n ] )
		n++;

	return n > 0 && text [ n - 1 ] == L'z';

}

int32_t decompiler::a64_var_code ( const builder& b, int32_t v, const base::list < int32_t >* codes ) {

	if ( v < 0 || v >= b.vars.count ( ) )
		return 0;

	if ( codes )
		return v < codes->count ( ) ? ( *codes ) [ static_cast < size_t > ( v ) ] : 0;

	if ( v >= b.var_types.count ( ) || b.var_types [ static_cast < size_t > ( v ) ].empty ( ) )
		return 0;

	return a64_code_parse ( b.var_types [ static_cast < size_t > ( v ) ].get ( ) );

}

int32_t decompiler::a64_value_code ( const builder& b, int32_t e, const base::list < int32_t >* codes, int32_t depth ) {

	if ( e < 0 || e >= b.exprs.count ( ) || depth > 24 )
		return 0;

	const expr& node = b.exprs [ static_cast < size_t > ( e ) ];

	if ( node.kind == op::VAR )
		return a64_var_code ( b, static_cast < int32_t > ( node.value ), codes );

	if ( node.kind != op::INTRINSIC )
		return 0;

	a64_signature shape;

	if ( !a64_sign ( b, e, codes, shape, depth + 1 ) )
		return 0;

	return shape.result;

}

bool decompiler::a64_vector_candidate ( const builder& b, int32_t v ) {

	if ( v < 0 || v >= b.vars.count ( ) )
		return false;

	const variable& item = b.vars [ static_cast < size_t > ( v ) ];

	if ( item.kind == var_kind::STACK || item.flags || item.cookie )
		return false;

	if ( b.vector_family ( item.family ) )
		return true;

	return item.family < 0 && v < b.var_types.count ( ) && a64_code_parse ( b.var_types [ static_cast < size_t > ( v ) ].get ( ) ) > 0;

}

bool decompiler::a64_sign ( const builder& b, int32_t e, const base::list < int32_t >* codes, a64_signature& out, int32_t depth ) {

	out = a64_signature ( );

	if ( e < 0 || e >= b.exprs.count ( ) || depth > 24 )
		return false;

	const expr& node = b.exprs [ static_cast < size_t > ( e ) ];

	if ( node.kind != op::INTRINSIC )
		return false;

	int32_t id = static_cast < int32_t > ( node.value );
	int32_t argc = node.arg_count < 8 ? node.arg_count : 8;
	int32_t have [ 8 ] = { };
	int32_t n = 0;

	for ( int32_t i = 0; i < argc; i++ )
		have [ i ] = a64_value_code ( b, b.args [ static_cast < size_t > ( node.first_arg + i ) ], codes, depth + 1 );

	auto put = [ & ] ( const wchar_t* part ) {

		while ( *part && n < 46 )
			out.name [ n++ ] = *part++;

		out.name [ n ] = 0;

	};

	auto suffix = [ & ] ( int32_t flavor, int32_t shape ) {

		a64_suffix ( flavor, shape, out.name, n, 46 );
		out.name [ n ] = 0;

	};

	out.shown = argc;

	if ( arm64_memory_intrinsic ( id ) ) {

		int32_t op = 0;
		int32_t count = 0;
		int32_t flavor = 0;
		int32_t shape = 0;

		a64_memory_parts ( id, op, count, flavor, shape );
		out.memory = true;
		out.op = op;
		out.count = count;
		out.flavor = flavor;
		out.shape = shape;
		put ( arm64_memory_name ( id ) );

		int32_t tuple = shape < 8 ? a64_code ( flavor, shape, count ) : 0;
		int32_t single = shape < 8 ? a64_code ( flavor, shape, 1 ) : 0;

		switch ( op ) {

			case a64_op_load:
			case a64_op_load_dup:
				out.result = tuple;
				break;

			case a64_op_load_lane:
				out.result = tuple;
				out.params [ 1 ] = tuple;
				break;

			case a64_op_store:
			case a64_op_store_lane:
			case a64_op_vstore:
				out.params [ 1 ] = op == a64_op_vstore ? single : tuple;
				break;

			case a64_op_member:
			case a64_op_vload:
				out.result = single;
				break;

			case a64_op_pack:
				out.result = tuple;

				for ( int32_t i = 0; i < argc; i++ )
					out.params [ i ] = single;

				break;

			case a64_op_recast:
			case a64_op_zero:
				out.result = tuple;
				break;

			default:
				break;

		}

		return true;

	}

	if ( id < arm64_vector_base || id >= arm64_vector_base + 128 * arm64_vector_slots )
		return false;

	int32_t index = ( id - arm64_vector_base ) / arm64_vector_slots;
	int32_t shape = ( id - arm64_vector_base ) % arm64_vector_slots;

	if ( index >= a64_vector_op_count || shape > 7 )
		return false;

	const a64_vector_op& entry = a64_vector_ops [ index ];
	int32_t kind = a64_vector_class ( entry.mnemonic );
	int32_t width = shape >> 1;
	bool q = ( shape & 1 ) != 0;
	int32_t flavor = entry.flavor == 3 ? 1 : entry.flavor;
	bool agnostic = kind == a64_int_any || kind == a64_any || kind == a64_mask_any || kind == a64_scalar_any || kind == a64_lane_get || kind == a64_lane_set || ( kind == a64_narrow && ( a64_same_name ( entry.mnemonic, "xtn" ) || a64_same_name ( entry.mnemonic, "shrn" ) ) ) || ( kind == a64_dup && entry.mnemonic [ 0 ] == 'd' );

	if ( agnostic ) {

		for ( int32_t i = kind == a64_lane_set ? 1 : 0; i < argc; i++ ) {

			if ( !have [ i ] || a64_code_count ( have [ i ] ) != 1 )
				continue;

			int32_t found = a64_code_flavor ( have [ i ] );

			if ( ( found == 2 || found == 3 ) && kind != a64_any && kind != a64_lane_get && kind != a64_lane_set && kind != a64_dup )
				found = 1;

			flavor = found;

			break;

		}

	}

	if ( flavor == 2 && width == 0 )
		flavor = 1;

	out.kind = kind;
	out.flavor = flavor;
	out.shape = shape;

	int32_t same = a64_code ( flavor, shape, 1 );
	int32_t wide = width < 3 ? a64_code ( flavor, ( width + 1 ) * 2 + 1, 1 ) : 0;

	for ( int32_t i = 0; i < argc; i++ )
		out.params [ i ] = same;

	bool high = a64_high_base ( entry.base );
	bool lane_form = false;
	const char* m = entry.mnemonic;

	if ( argc >= 2 && entry.suffix == 0 && b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( node.first_arg + argc - 1 ) ] ) ].kind == op::CONST ) {

		const char* const by_element [ ] = { "mul", "mla", "mls", "fmul", "fmla", "fmls", "fmulx", "umull", "smull", "umull2", "smull2", "umlal", "smlal" };

		for ( const char* item : by_element ) {

			const char* a = item;
			const char* c = m;

			while ( *a && *a == *c ) {

				a++;
				c++;

			}

			if ( !*a && !*c )
				lane_form = true;

		}

	}

	switch ( kind ) {

		case a64_mask:
		case a64_mask_any:
			out.result = a64_code ( 1, shape, 1 );
			break;

		case a64_scalar:
		case a64_scalar_any:
		case a64_lane_get:
			out.result = 0;
			break;

		case a64_wide:
			out.result = wide;
			break;

		case a64_wide_acc:
		case a64_wide_add:
			out.result = wide;
			out.params [ 0 ] = wide;
			break;

		case a64_narrow:
			out.result = width > 0 ? a64_code ( flavor, ( width - 1 ) * 2, 1 ) : 0;
			break;

		case a64_pair_long:
		case a64_pair_acc:
			out.result = width < 3 ? a64_code ( flavor, ( width + 1 ) * 2 + ( q ? 1 : 0 ), 1 ) : 0;

			if ( kind == a64_pair_acc )
				out.params [ 0 ] = out.result;

			break;

		case a64_to_float:
			out.result = a64_code ( 2, shape, 1 );
			out.params [ 0 ] = a64_code ( entry.flavor == 1 ? 1 : 0, shape, 1 );
			break;

		case a64_to_signed:
		case a64_to_unsigned:
			out.result = a64_code ( kind == a64_to_signed ? 0 : 1, shape, 1 );
			out.params [ 0 ] = a64_code ( 2, shape, 1 );
			break;

		case a64_to_double:
			out.result = a64_code ( 2, 7, 1 );
			out.params [ 0 ] = a64_code ( 2, shape, 1 );
			break;

		case a64_lane_set:
			out.result = same;
			out.params [ 0 ] = 0;
			break;

		case a64_dup:
			out.result = same;
			out.params [ 0 ] = argc == 2 ? a64_code ( flavor, shape | 1, 1 ) : 0;
			break;

		default:
			out.result = same;
			break;

	}

	if ( a64_same_name ( m, "bsl" ) || a64_same_name ( m, "bit" ) || a64_same_name ( m, "bif" ) ) {

		out.params [ 0 ] = a64_code ( 1, shape, 1 );

		if ( argc == 3 && m [ 1 ] == 'i' ) {

			if ( m [ 2 ] == 't' ) {

				out.order [ 0 ] = 2;
				out.order [ 1 ] = 1;
				out.order [ 2 ] = 0;

			} else {

				out.order [ 0 ] = 2;
				out.order [ 1 ] = 0;
				out.order [ 2 ] = 1;

			}

			int32_t remapped [ 3 ] = { a64_code ( 1, shape, 1 ), same, same };

			for ( int32_t i = 0; i < 3; i++ )
				out.params [ out.order [ i ] ] = remapped [ i ];

			put ( L"vbsl" );
			put ( q ? L"q_" : L"_" );
			suffix ( flavor, shape );

			return true;

		}

	}

	for ( int32_t i = 0; i < argc; i++ ) {

		const expr& passed = b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( node.first_arg + i ) ] ) ];

		if ( ( passed.kind == op::CONST && passed.size < 8 ) || passed.kind == op::REAL )
			out.params [ i ] = 0;

	}

	if ( ( kind == a64_mask || kind == a64_mask_any ) && argc == 2 ) {

		const expr& last = b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( node.first_arg + 1 ) ] ) ];

		if ( ( last.kind == op::CONST || last.kind == op::REAL ) && last.value == 0 ) {

			out.skip = 1;
			out.shown = 1;

		}

	}

	if ( kind == a64_to_float || kind == a64_to_signed || kind == a64_to_unsigned ) {

		const wchar_t* const widths [ 4 ] = { L"8", L"16", L"32", L"64" };

		put ( L"vcvt" );
		put ( q ? L"q_" : L"_" );

		if ( kind == a64_to_float ) {

			put ( L"f" );
			put ( widths [ width ] );
			put ( L"_" );
			put ( entry.flavor == 1 ? L"u" : L"s" );
			put ( widths [ width ] );

		} else {

			put ( kind == a64_to_signed ? L"s" : L"u" );
			put ( widths [ width ] );
			put ( L"_f" );
			put ( widths [ width ] );

		}

		return true;

	}

	if ( kind == a64_to_double ) {

		put ( q ? L"vcvt_high_f64_f32" : L"vcvt_f64_f32" );

		return true;

	}

	put ( entry.base );

	if ( out.skip >= 0 && entry.base [ 0 ] && !a64_zero_base ( entry.base ) )
		put ( L"z" );

	bool quad = q && !high && kind != a64_narrow;

	if ( entry.suffix == 2 )
		put ( quad || q ? L"q_lane" : L"_lane" );
	else {

		if ( quad )
			put ( L"q" );

		if ( kind == a64_dup && argc == 2 )
			put ( L"_laneq" );
		else if ( entry.suffix == 1 )
			put ( L"_n" );
		else if ( lane_form )
			put ( L"_laneq" );

	}

	put ( L"_" );
	suffix ( flavor, shape );

	return true;

}

bool decompiler::a64_zero_vector ( const builder& b, int32_t e ) {

	if ( e < 0 || e >= b.exprs.count ( ) )
		return false;

	const expr& node = b.exprs [ static_cast < size_t > ( e ) ];
	int32_t id = static_cast < int32_t > ( node.value );

	if ( node.kind != op::INTRINSIC || node.arg_count != 1 || id < arm64_vector_base || id >= arm64_vector_base + 128 * arm64_vector_slots )
		return false;

	int32_t index = ( id - arm64_vector_base ) / arm64_vector_slots;

	if ( index >= a64_vector_op_count || a64_vector_class ( a64_vector_ops [ index ].mnemonic ) != a64_dup || ( a64_vector_ops [ index ].mnemonic [ 0 ] == 'm' && a64_vector_ops [ index ].mnemonic [ 1 ] == 'v' ) )
		return false;

	const expr& passed = b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( node.first_arg ) ] ) ];

	return passed.kind == op::CONST && passed.value == 0;

}

int32_t decompiler::a64_intrinsic ( builder& b, int32_t id, uint8_t size, const int32_t* list, int32_t count ) {

	int32_t made = b.make ( op::INTRINSIC, size, -1, -1, id, FLOATING );

	b.exprs [ static_cast < size_t > ( made ) ].first_arg = b.args.count ( );

	for ( int32_t i = 0; i < count; i++ )
		b.args.push ( list [ i ] );

	b.exprs [ static_cast < size_t > ( made ) ].arg_count = count;
	b.deepen ( made );

	return made;

}

void decompiler::arm64_vector_types ( builder& b ) {

	int32_t total = b.vars.count ( );
	base::list < int32_t > codes;
	base::list < int32_t > demand;

	if ( b.var_types.count ( ) < total )
		b.var_types.resize ( static_cast < size_t > ( total ) );

	auto walk = [ & ] ( auto& self, int32_t e, int32_t depth, bool& changed ) -> void {

		if ( e < 0 || e >= b.exprs.count ( ) || depth > 48 )
			return;

		const expr& node = b.exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind == op::INTRINSIC ) {

			a64_signature shape;

			if ( a64_sign ( b, e, &codes, shape, 0 ) ) {

				for ( int32_t i = 0; i < node.arg_count && i < 8; i++ ) {

					const expr& passed = b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( node.first_arg + i ) ] ) ];
					int32_t v = passed.kind == op::VAR ? static_cast < int32_t > ( passed.value ) : -1;

					if ( v < 0 || !shape.params [ i ] || !a64_vector_candidate ( b, v ) )
						continue;

					if ( !codes [ static_cast < size_t > ( v ) ] ) {

						codes [ static_cast < size_t > ( v ) ] = shape.params [ i ];
						changed = true;

					} else if ( codes [ static_cast < size_t > ( v ) ] != shape.params [ i ] && a64_code_count ( shape.params [ i ] ) == 1 && a64_code_shape ( shape.params [ i ] ) == a64_code_shape ( codes [ static_cast < size_t > ( v ) ] ) && !( shape.kind == a64_int_any || shape.kind == a64_any || shape.kind == a64_mask_any ) )
						demand [ static_cast < size_t > ( v ) ] = shape.params [ i ];

				}

			}

		}

		self ( self, node.a, depth + 1, changed );
		self ( self, node.b, depth + 1, changed );
		self ( self, node.c, depth + 1, changed );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, b.args [ static_cast < size_t > ( node.first_arg + i ) ], depth + 1, changed );

	};

	auto infer = [ & ] ( ) {

		codes.clear ( );
		codes.fill ( static_cast < size_t > ( total ), 0 );
		demand.clear ( );
		demand.fill ( static_cast < size_t > ( total ), 0 );

		for ( int32_t v = 0; v < total; v++ ) {

			if ( b.vars [ static_cast < size_t > ( v ) ].family < 0 && !b.var_types [ static_cast < size_t > ( v ) ].empty ( ) )
				codes [ static_cast < size_t > ( v ) ] = a64_code_parse ( b.var_types [ static_cast < size_t > ( v ) ].get ( ) );

		}

		for ( int32_t round = 0; round < 8; round++ ) {

			bool changed = false;
			bool weak = round >= 6;

			for ( const statement& line : b.statements ) {

				if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
					continue;

				if ( line.kind == stmt::ASSIGN && line.left >= 0 && line.right >= 0 && b.exprs [ static_cast < size_t > ( line.left ) ].kind == op::VAR ) {

					int32_t v = static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( line.left ) ].value );
					const expr& right = b.exprs [ static_cast < size_t > ( line.right ) ];
					int32_t found = a64_value_code ( b, line.right, &codes, 0 );

					if ( found && ( weak || !a64_zero_vector ( b, line.right ) ) && a64_vector_candidate ( b, v ) && !codes [ static_cast < size_t > ( v ) ] ) {

						codes [ static_cast < size_t > ( v ) ] = found;
						changed = true;

					}

					if ( right.kind == op::VAR && codes [ static_cast < size_t > ( v ) ] && a64_vector_candidate ( b, static_cast < int32_t > ( right.value ) ) && !codes [ static_cast < size_t > ( right.value ) ] ) {

						codes [ static_cast < size_t > ( right.value ) ] = codes [ static_cast < size_t > ( v ) ];
						changed = true;

					}

				}

				walk ( walk, line.left, 0, changed );
				walk ( walk, line.right, 0, changed );

			}

			for ( const block_code& block : b.code ) {

				walk ( walk, block.condition, 0, changed );
				walk ( walk, block.returned, 0, changed );

			}

			if ( !changed && round < 6 )
				round = 5;
			else if ( !changed )
				break;

		}

	};

	infer ( );

	bool refined = false;

	for ( const statement& line : b.statements ) {

		if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 || b.exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
			continue;

		int32_t v = static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( line.left ) ].value );
		expr& right = b.exprs [ static_cast < size_t > ( line.right ) ];
		int32_t op = 0;
		int32_t count = 0;
		int32_t flavor = 0;
		int32_t shape = 0;

		if ( v < 0 || v >= total || right.kind != op::INTRINSIC || !a64_memory_parts ( static_cast < int32_t > ( right.value ), op, count, flavor, shape ) )
			continue;

		if ( op == a64_op_member && demand [ static_cast < size_t > ( v ) ] && right.arg_count == 2 ) {

			const expr& tuple = b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( right.first_arg ) ] ) ];

			if ( tuple.kind == op::VAR && tuple.value >= 0 && tuple.value < total )
				demand [ static_cast < size_t > ( tuple.value ) ] = demand [ static_cast < size_t > ( v ) ];

		}

	}

	for ( statement& line : b.statements ) {

		if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 || b.exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR )
			continue;

		int32_t v = static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( line.left ) ].value );
		int32_t op = 0;
		int32_t count = 0;
		int32_t flavor = 0;
		int32_t shape = 0;

		if ( v < 0 || v >= total || !demand [ static_cast < size_t > ( v ) ] || b.exprs [ static_cast < size_t > ( line.right ) ].kind != op::INTRINSIC || !a64_memory_parts ( static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( line.right ) ].value ), op, count, flavor, shape ) )
			continue;

		if ( op != a64_op_load && op != a64_op_load_dup && op != a64_op_load_lane )
			continue;

		int32_t wanted = a64_code_flavor ( demand [ static_cast < size_t > ( v ) ] );

		if ( wanted == flavor )
			continue;

		b.exprs [ static_cast < size_t > ( line.right ) ].value = a64_memory_id ( op, count, wanted, shape );

		if ( b.vars [ static_cast < size_t > ( v ) ].family < 0 ) {

			wchar_t text [ 32 ];

			a64_code_text ( a64_code ( wanted, shape, count ), text, 32 );
			b.var_types [ static_cast < size_t > ( v ) ].set ( text );

		}

		refined = true;

	}

	if ( refined )
		infer ( );

	for ( int32_t v = 0; v < total; v++ ) {

		if ( !codes [ static_cast < size_t > ( v ) ] || !b.var_types [ static_cast < size_t > ( v ) ].empty ( ) )
			continue;

		wchar_t text [ 32 ];

		a64_code_text ( codes [ static_cast < size_t > ( v ) ], text, 32 );
		b.var_types [ static_cast < size_t > ( v ) ].set ( text );
		b.vars [ static_cast < size_t > ( v ) ].bits |= FLOATING;

		if ( a64_code_bytes ( codes [ static_cast < size_t > ( v ) ] ) == 16 )
			b.vars [ static_cast < size_t > ( v ) ].size = 16;

	}

	int32_t count = b.statements.count ( );

	for ( int32_t s = 0; s < count; s++ ) {

		statement line = b.statements [ static_cast < size_t > ( s ) ];

		if ( line.left < 0 || line.right < 0 )
			continue;

		const expr left = b.exprs [ static_cast < size_t > ( line.left ) ];
		const expr right = b.exprs [ static_cast < size_t > ( line.right ) ];

		if ( line.kind == stmt::ASSIGN && left.kind == op::VAR ) {

			int32_t wanted = a64_var_code ( b, static_cast < int32_t > ( left.value ), &codes );

			if ( !wanted || a64_code_count ( wanted ) != 1 )
				continue;

			if ( a64_zero_vector ( b, line.right ) ) {

				b.statements [ static_cast < size_t > ( s ) ].right = a64_intrinsic ( b, a64_memory_id ( a64_op_zero, 1, a64_code_flavor ( wanted ), a64_code_shape ( wanted ) ), static_cast < uint8_t > ( a64_code_bytes ( wanted ) ), nullptr, 0 );

				continue;

			}

			if ( right.kind == op::LOAD && right.a >= 0 && right.size == a64_code_bytes ( wanted ) ) {

				int32_t list [ 1 ] = { right.a };

				b.statements [ static_cast < size_t > ( s ) ].right = a64_intrinsic ( b, a64_memory_id ( a64_op_vload, 1, a64_code_flavor ( wanted ), a64_code_shape ( wanted ) ), right.size, list, 1 );

				continue;

			}

			int32_t found = a64_value_code ( b, line.right, &codes, 0 );

			if ( found && found != wanted && a64_code_count ( found ) == 1 && a64_code_bytes ( found ) == a64_code_bytes ( wanted ) ) {

				int32_t list [ 1 ] = { line.right };

				b.statements [ static_cast < size_t > ( s ) ].right = a64_intrinsic ( b, a64_memory_id ( a64_op_recast, 1, a64_code_flavor ( wanted ), a64_code_shape ( wanted ) ), right.size, list, 1 );

			}

			continue;

		}

		if ( line.kind == stmt::STORE && left.kind == op::LOAD && left.a >= 0 && ( left.size == 8 || left.size == 16 ) ) {

			int32_t found = a64_value_code ( b, line.right, &codes, 0 );

			if ( !found || a64_code_count ( found ) != 1 || a64_code_bytes ( found ) != left.size )
				continue;

			int32_t list [ 2 ] = { left.a, line.right };
			int32_t made = a64_intrinsic ( b, a64_memory_id ( a64_op_vstore, 1, a64_code_flavor ( found ), a64_code_shape ( found ) ), left.size, list, 2 );

			b.statements [ static_cast < size_t > ( s ) ].kind = stmt::EXPR;
			b.statements [ static_cast < size_t > ( s ) ].left = -1;
			b.statements [ static_cast < size_t > ( s ) ].right = made;

		}

	}

	if ( !b.returns_value || !b.returns_float )
		return;

	int32_t returned = 0;
	bool mixed = false;

	for ( const block_code& block : b.code ) {

		if ( !block.reachable || block.end != term::RETURN || block.returned < 0 )
			continue;

		int32_t found = a64_value_code ( b, block.returned, &codes, 0 );

		if ( !found || ( returned && found != returned ) )
			mixed = true;

		returned = found;

	}

	if ( returned && !mixed ) {

		wchar_t text [ 32 ];

		a64_code_text ( returned, text, 32 );
		b.result_text.set ( text );
		b.return_size = static_cast < uint8_t > ( a64_code_bytes ( returned ) );

	}

}
