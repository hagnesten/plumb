#include "typelib/printer/printer.h"

void typelib::append_text ( base::list < char >& out, const char* text ) {

	for ( ; text && *text; text++ )
		out.push ( *text );

}

void typelib::append_number ( base::list < char >& out, int64_t value ) {

	char digits [ 24 ];
	int32_t count = 0;
	bool negative = value < 0;
	uint64_t left = negative ? 0 - static_cast < uint64_t > ( value ) : static_cast < uint64_t > ( value );

	do {

		digits [ count++ ] = static_cast < char > ( '0' + left % 10 );
		left /= 10;

	} while ( left && count < 24 );

	if ( negative )
		out.push ( '-' );

	while ( count )
		out.push ( digits [ --count ] );

}

void typelib::base_text ( const store& db, int32_t type, base::list < char >& out ) {

	if ( type < 0 || type >= db.types.count ( ) ) {

		append_text ( out, "int" );

		return;

	}

	const type_entry& entry = db.types [ static_cast < size_t > ( type ) ];

	switch ( entry.kind ) {

		case type_kind::BUILTIN:
			append_text ( out, basic_names [ static_cast < int32_t > ( entry.primitive ) ] );
			break;

		case type_kind::TYPEDEF:

			if ( entry.name )
				append_text ( out, db.name_of ( entry.name ) );
			else
				base_text ( db, entry.target, out );

			break;

		case type_kind::STRUCTURE:
		case type_kind::UNIFIED:
		case type_kind::ENUMERATED:

			append_text ( out, entry.kind == type_kind::STRUCTURE ? "struct " : ( entry.kind == type_kind::UNIFIED ? "union " : "enum " ) );
			append_text ( out, entry.name ? db.name_of ( entry.name ) : "<anonymous>" );
			break;

		default:
			append_text ( out, "int" );
			break;

	}

}

void typelib::type_text ( const store& db, int32_t type, const char* name, base::list < char >& out, int32_t depth ) {

	base::list < char > inner;
	base::list < char > prefix;

	append_text ( inner, name );

	auto wrap = [ & ] ( const char* before, const char* after ) {

		base::list < char > fresh;

		append_text ( fresh, before );

		for ( char c : inner )
			fresh.push ( c );

		append_text ( fresh, after );
		inner = base::move ( fresh );

	};

	auto quals_text = [ & ] ( uint8_t quals, base::list < char >& into ) {

		if ( quals & QUAL_CONST )
			append_text ( into, "const " );

		if ( quals & QUAL_VOLATILE )
			append_text ( into, "volatile " );

		if ( quals & QUAL_RESTRICT )
			append_text ( into, "restrict " );

	};

	int32_t current = type;

	for ( int32_t guard = 0; guard < 64 && current >= 0 && current < db.types.count ( ); guard++ ) {

		const type_entry& entry = db.types [ static_cast < size_t > ( current ) ];

		if ( entry.kind == type_kind::POINTER ) {

			int32_t target = entry.target;

			while ( target >= 0 && db.types [ static_cast < size_t > ( target ) ].kind == type_kind::QUALIFIED )
				target = db.types [ static_cast < size_t > ( target ) ].target;

			bool group = target >= 0 && ( db.types [ static_cast < size_t > ( target ) ].kind == type_kind::FUNCTION || db.types [ static_cast < size_t > ( target ) ].kind == type_kind::ARRAY );

			if ( group )
				wrap ( "(*", ")" );
			else
				wrap ( "*", "" );

			current = entry.target;

			continue;

		}

		if ( entry.kind == type_kind::QUALIFIED ) {

			int32_t target = entry.target;

			if ( target >= 0 && db.types [ static_cast < size_t > ( target ) ].kind == type_kind::POINTER ) {

				base::list < char > words;

				quals_text ( entry.quals, words );
				words.push ( 0 );
				wrap ( words.data ( ), "" );

			} else
				quals_text ( entry.quals, prefix );

			current = target;

			continue;

		}

		if ( entry.kind == type_kind::ARRAY ) {

			base::list < char > size;

			size.push ( '[' );

			if ( entry.length >= 0 )
				append_number ( size, entry.length );

			size.push ( ']' );
			size.push ( 0 );
			wrap ( "", size.data ( ) );
			current = entry.target;

			continue;

		}

		if ( entry.kind == type_kind::FUNCTION ) {

			base::list < char > params;

			params.push ( '(' );

			for ( int32_t i = 0; i < entry.count; i++ ) {

				const param_entry& item = db.params [ static_cast < size_t > ( entry.first + i ) ];

				if ( i )
					append_text ( params, ", " );

				if ( depth < 8 )
					type_text ( db, item.type, item.name ? db.name_of ( item.name ) : "", params, depth + 1 );
				else
					append_text ( params, "..." );

			}

			if ( entry.flags & TYPE_VARIADIC )
				append_text ( params, entry.count ? ", ..." : "..." );
			else if ( !entry.count && !( entry.flags & TYPE_UNSPECIFIED ) )
				append_text ( params, "void" );

			params.push ( ')' );
			params.push ( 0 );

			if ( entry.call != convention::DEFAULT ) {

				base::list < char > call;

				append_text ( call, convention_names [ static_cast < int32_t > ( entry.call ) ] );
				call.push ( ' ' );
				call.push ( 0 );

				if ( !inner.empty ( ) && inner [ 0 ] == '(' ) {

					base::list < char > fresh;

					fresh.push ( '(' );
					append_text ( fresh, call.data ( ) );

					for ( int32_t k = 1; k < inner.count ( ); k++ )
						fresh.push ( inner [ static_cast < size_t > ( k ) ] );

					inner = base::move ( fresh );

				} else
					wrap ( call.data ( ), "" );

			}

			wrap ( "", params.data ( ) );
			current = entry.target;

			continue;

		}

		for ( char c : prefix )
			out.push ( c );

		base_text ( db, current, out );

		if ( !inner.empty ( ) ) {

			if ( inner [ 0 ] != '[' && inner [ 0 ] != '(' )
				out.push ( ' ' );
			else if ( inner [ 0 ] == '(' )
				out.push ( ' ' );

			for ( char c : inner )
				out.push ( c );

		}

		return;

	}

	append_text ( out, "int " );

	for ( char c : inner )
		out.push ( c );

}

void typelib::function_text ( const store& db, int32_t function, base::list < char >& out ) {

	if ( function < 0 || function >= db.functions.count ( ) )
		return;

	const function_entry& entry = db.functions [ static_cast < size_t > ( function ) ];

	type_text ( db, entry.type, db.name_of ( entry.name ), out );

}

void typelib::record_text ( const store& db, int32_t type, base::list < char >& out ) {

	int32_t base = db.strip ( type );

	if ( base < 0 || !db.is_record ( base ) )
		return;

	const type_entry& entry = db.types [ static_cast < size_t > ( base ) ];

	base_text ( db, base, out );
	append_text ( out, " { // size " );
	append_number ( out, entry.size );
	append_text ( out, ", align " );
	append_number ( out, entry.align );
	out.push ( '\n' );

	for ( int32_t i = 0; i < entry.count; i++ ) {

		const field_entry& item = db.fields [ static_cast < size_t > ( entry.first + i ) ];

		append_text ( out, "    " );
		type_text ( db, item.type, item.name ? db.name_of ( item.name ) : "", out );

		if ( item.flags & FIELD_BITFIELD ) {

			append_text ( out, " : " );
			append_number ( out, item.width );

		}

		append_text ( out, "; // +" );
		append_number ( out, item.offset );

		if ( item.flags & FIELD_BITFIELD ) {

			append_text ( out, " bit " );
			append_number ( out, item.bit );

		}

		out.push ( '\n' );

	}

	append_text ( out, "};\n" );

}
