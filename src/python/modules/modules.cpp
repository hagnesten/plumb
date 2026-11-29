#include "python/modules/modules.h"
#include "python/dict/dict.h"
#include "python/floats/floats.h"
#include "python/format/format.h"
#include "python/operators/operators.h"
#include "base/strings/strings.h"

const wchar_t* const python::plumb_functions [ ] = {
	L"disassemble", L"decompile", L"functions", L"name", L"set_name", L"read_bytes", L"byte", L"word", L"dword", L"qword",
	L"refs_to", L"refs_from", L"xrefs", L"here"
};

const int32_t python::plumb_function_count = sizeof ( plumb_functions ) / sizeof ( plumb_functions [ 0 ] );

bool python::address_of ( const value& item, uint64_t& out ) {

	if ( item.tag == kind::INT || item.tag == kind::BOOL ) {

		out = static_cast < uint64_t > ( item.number );

		return true;

	}

	if ( item.is ( shape::BIG ) ) {

		const big& number = as_big ( item )->number;
		uint64_t low = 0;

		if ( number.limbs.count ( ) > 0 )
			low = number.limbs [ 0 ];

		if ( number.limbs.count ( ) > 1 )
			low |= static_cast < uint64_t > ( number.limbs [ 1 ] ) << 32;

		out = number.negative ? static_cast < uint64_t > ( 0 ) - low : low;

		return true;

	}

	return false;

}

bool python::interpreter::import_module ( int32_t name, value& out ) {

	for ( const value& known : modules ) {

		if ( static_cast < const module_object* > ( known.item )->native == name ) {

			out = known;

			return true;

		}

	}

	if ( name != W_PLUMB && name != W_MATH )
		return raise_text ( W_IMPORT_ERROR, L"No module named '", code.name_text ( name ), L"'" );

	module_object* made = create < module_object > ( memory, shape::MODULE );
	value held = value::adopt ( made );

	made->name = code.names [ static_cast < size_t > ( name ) ];
	made->native = name;

	if ( name == W_PLUMB ) {

		for ( int32_t i = 0; i < plumb_function_count; i++ ) {

			builtin_object* function = create < builtin_object > ( memory, shape::BUILTIN );
			value label = make_str ( plumb_functions [ i ] );

			function->name = W_HOST_CALL;
			function->label = label;

			if ( !table_set ( made->attributes, label, value::adopt ( function ) ) )
				return false;

		}

	} else {

		const int32_t functions [ ] = { W_SQRT, W_FLOOR, W_CEIL, W_TRUNC, W_GCD, W_ISQRT, W_FABS };

		for ( int32_t function_name : functions ) {

			builtin_object* function = create < builtin_object > ( memory, shape::BUILTIN );

			function->name = function_name;
			function->self = held;

			if ( !table_set ( made->attributes, code.names [ static_cast < size_t > ( function_name ) ], value::adopt ( function ) ) )
				return false;

		}

		table_set ( made->attributes, code.names [ W_PI ], value::real ( 3.141592653589793 ) );
		table_set ( made->attributes, code.names [ W_E ], value::real ( 2.718281828459045 ) );
		table_set ( made->attributes, code.names [ W_INF ], value::real ( __builtin_huge_val ( ) ) );
		table_set ( made->attributes, code.names [ W_NAN ], value::real ( __builtin_nan ( "" ) ) );

	}

	modules.push ( held );
	out = held;

	return true;

}

bool python::interpreter::module_attribute ( module_object* module, int32_t name, value& out, bool& found ) {

	found = true;

	if ( name == W_D_NAME ) {

		out = module->name;

		return true;

	}

	const entry* known = find_text ( module->attributes, as_str ( code.names [ static_cast < size_t > ( name ) ] ) );

	if ( known ) {

		out = known->item;

		return true;

	}

	const wchar_t* text = code.name_text ( name );

	if ( module->native == W_PLUMB && !( text [ 0 ] == L'_' && text [ 1 ] == L'_' ) ) {

		builtin_object* function = create < builtin_object > ( memory, shape::BUILTIN );

		function->name = W_HOST_CALL;
		function->label = code.names [ static_cast < size_t > ( name ) ];
		out = value::adopt ( function );

		return table_set ( module->attributes, code.names [ static_cast < size_t > ( name ) ], out );

	}

	found = false;

	return true;

}

bool python::interpreter::call_host ( const builtin_object* builtin, const arguments& given, value& out ) {

	const wchar_t* name = as_str ( builtin->label )->text ( );

	if ( !current )
		return raise_text ( W_RUNTIME_ERROR, L"plumb is not available here" );

	auto host_failed = [ & ] ( ) {

		const wchar_t* reason = current->failure ( );

		if ( reason && reason [ 0 ] )
			return raise_text ( W_RUNTIME_ERROR, reason );

		return raise_text ( W_RUNTIME_ERROR, L"plumb.", name, L"() failed" );

	};

	auto address = [ & ] ( int32_t index, uint64_t& where ) {

		if ( index >= given.count )
			return type_error ( L"plumb.", name, L"() needs an address" );

		if ( !address_of ( given.items [ index ], where ) )
			return type_error ( L"plumb.", name, L"() address must be an int" );

		return true;

	};

	auto numbers = [ & ] ( const base::list < uint64_t >& found ) {

		sequence_object* made = new_sequence ( memory, shape::LIST );

		out = value::adopt ( made );

		for ( uint64_t item : found )
			made->items.push ( make_unsigned ( item ) );

		return true;

	};

	bool counted = given.named_count == 0;

	if ( base::same_text ( name, L"disassemble" ) ) {

		uint64_t where = 0;
		int64_t count = 20;
		const value* count_given = keyword ( given, W_COUNT );
		base::list < wchar_t > text;

		if ( !address ( 0, where ) )
			return false;

		if ( given.count > 1 && !index_of ( given.items [ 1 ], count ) )
			return false;

		if ( count_given && !index_of ( *count_given, count ) )
			return false;

		if ( count < 1 )
			count = 1;

		if ( count > 100000 )
			count = 100000;

		if ( !current->disassemble ( where, static_cast < int32_t > ( count ), text ) )
			return host_failed ( );

		out = text_value ( text );

		return true;

	}

	if ( base::same_text ( name, L"decompile" ) || base::same_text ( name, L"name" ) ) {

		uint64_t where = 0;
		base::list < wchar_t > text;

		if ( !counted || !expect_count ( given, 1, 1, name ) || !address ( 0, where ) )
			return counted ? false : type_error ( L"plumb.", name, L"() takes no keyword arguments" );

		bool ok = name [ 0 ] == L'd' ? current->decompile ( where, text ) : current->name ( where, text );

		if ( !ok ) {

			if ( name [ 0 ] == L'n' ) {

				out = value::none ( );

				return true;

			}

			return host_failed ( );

		}

		out = text_value ( text );

		return true;

	}

	if ( base::same_text ( name, L"functions" ) ) {

		base::list < uint64_t > found;

		if ( !expect_count ( given, 0, 0, name ) )
			return false;

		if ( !current->functions ( found ) )
			return host_failed ( );

		return numbers ( found );

	}

	if ( base::same_text ( name, L"set_name" ) ) {

		uint64_t where = 0;

		if ( !expect_count ( given, 2, 2, name ) || !address ( 0, where ) )
			return false;

		if ( !given.items [ 1 ].is ( shape::STR ) )
			return type_error ( L"plumb.set_name() name must be a str" );

		out = value::boolean ( current->set_name ( where, as_str ( given.items [ 1 ] )->text ( ) ) );

		return true;

	}

	if ( base::same_text ( name, L"read_bytes" ) ) {

		uint64_t where = 0;
		int64_t size = 0;
		base::list < uint8_t > data;

		if ( !expect_count ( given, 2, 2, name ) || !address ( 0, where ) || !index_of ( given.items [ 1 ], size ) )
			return false;

		if ( size < 0 || size > 16 * 1024 * 1024 )
			return raise_text ( W_VALUE_ERROR, L"plumb.read_bytes() size must be between 0 and 16 MB" );

		if ( !current->read_bytes ( where, static_cast < int32_t > ( size ), data ) )
			return host_failed ( );

		out = make_bytes ( data.data ( ), data.count ( ) );

		return true;

	}

	if ( base::same_text ( name, L"byte" ) || base::same_text ( name, L"word" ) || base::same_text ( name, L"dword" ) || base::same_text ( name, L"qword" ) ) {

		uint64_t where = 0;
		int32_t size = name [ 0 ] == L'b' ? 1 : ( name [ 0 ] == L'w' ? 2 : ( name [ 0 ] == L'd' ? 4 : 8 ) );
		base::list < uint8_t > data;

		if ( !expect_count ( given, 1, 1, name ) || !address ( 0, where ) )
			return false;

		if ( !current->read_bytes ( where, size, data ) || data.count ( ) < size )
			return host_failed ( );

		uint64_t number = 0;

		for ( int32_t i = size - 1; i >= 0; i-- )
			number = ( number << 8 ) | data [ static_cast < size_t > ( i ) ];

		out = make_unsigned ( number );

		return true;

	}

	if ( base::same_text ( name, L"refs_to" ) || base::same_text ( name, L"xrefs" ) || base::same_text ( name, L"refs_from" ) ) {

		uint64_t where = 0;
		base::list < uint64_t > found;

		if ( !expect_count ( given, 1, 1, name ) || !address ( 0, where ) )
			return false;

		bool ok = base::same_text ( name, L"refs_from" ) ? current->refs_from ( where, found ) : current->refs_to ( where, found );

		if ( !ok )
			return host_failed ( );

		return numbers ( found );

	}

	if ( base::same_text ( name, L"here" ) ) {

		uint64_t where = 0;

		if ( !expect_count ( given, 0, 0, name ) )
			return false;

		if ( !current->here ( where ) )
			return host_failed ( );

		out = make_unsigned ( where );

		return true;

	}

	if ( !counted )
		return type_error ( L"plumb.", name, L"() takes no keyword arguments" );

	bool known = false;
	value result = value::none ( );

	if ( !current->call ( *this, name, given.items, given.count, result, known ) ) {

		if ( !raised.empty ( ) )
			return false;

		if ( !known )
			return raise_text ( W_ATTRIBUTE_ERROR, L"module 'plumb' has no function '", name, L"'" );

		return host_failed ( );

	}

	out = result.empty ( ) ? value::none ( ) : result;

	return true;

}

bool python::interpreter::call_math ( const builtin_object* builtin, const arguments& given, value& out ) {

	const wchar_t* name = code.name_text ( builtin->name );

	if ( builtin->name == W_GCD ) {

		big result;

		for ( int32_t i = 0; i < given.count; i++ ) {

			big next;

			if ( !to_big ( given.items [ i ], next ) )
				return type_error ( L"gcd() arguments must be integers" );

			next.negative = false;

			while ( !big_zero ( next ) ) {

				big quotient;
				big remainder;

				big_divide ( quotient, remainder, result, next );
				result = next;
				next = remainder;

			}

		}

		result.negative = false;
		out = big_value ( result );

		return true;

	}

	if ( !expect_count ( given, 1, 1, name ) )
		return false;

	const value& item = given.items [ 0 ];

	if ( builtin->name == W_ISQRT ) {

		big number;

		if ( !to_big ( item, number ) )
			return type_error ( L"isqrt() argument must be an integer" );

		if ( number.negative )
			return raise_text ( W_VALUE_ERROR, L"isqrt() argument must be nonnegative" );

		if ( big_zero ( number ) ) {

			out = value::integer ( 0 );

			return true;

		}

		big guess;
		big one;

		big_from_signed ( one, 1 );
		big_shift_left ( guess, one, ( big_bit_length ( number ) + 1 ) / 2 );

		for ( ;; ) {

			big quotient;
			big remainder;
			big next;

			big_divide ( quotient, remainder, number, guess );
			big_add ( next, guess, quotient );
			big_shift_right ( next, next, 1 );

			if ( big_compare ( next, guess ) >= 0 )
				break;

			guess = next;

		}

		out = big_value ( guess );

		return true;

	}

	if ( ( builtin->name == W_FLOOR || builtin->name == W_CEIL || builtin->name == W_TRUNC ) && is_integer ( item ) ) {

		out = item.tag == kind::BOOL ? value::integer ( item.number ) : item;

		return true;

	}

	double x = 0.0;

	if ( !to_float ( item, x ) )
		return false;

	switch ( builtin->name ) {

		case W_SQRT:

			if ( x < 0.0 )
				return raise_text ( W_VALUE_ERROR, L"math domain error" );

			out = value::real ( float_sqrt ( x ) );

			return true;

		case W_FABS:
			out = value::real ( x < 0.0 ? -x : x );
			return true;

		default: {

			double whole = builtin->name == W_FLOOR ? float_floor ( x ) : ( builtin->name == W_CEIL ? float_ceil ( x ) : float_trunc ( x ) );
			value given_value = value::real ( whole );
			arguments call;

			call.items = &given_value;
			call.count = 1;

			return construct_native ( W_INT, call, out );

		}

	}

}
