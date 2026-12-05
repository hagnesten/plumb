#include "decompiler/interproc/store/store.h"
#include "decompiler/prototypes/prototypes.h"
#include "base/strings/strings.h"

int32_t decompiler::derived_store::slot_of ( uint64_t function ) const {

	if ( slots.empty ( ) )
		return -1;

	uint32_t mask = static_cast < uint32_t > ( slots.count ( ) - 1 );
	uint32_t slot = static_cast < uint32_t > ( ( function * 0x9E3779B97F4A7C15ull ) >> 32 ) & mask;

	while ( slots [ slot ] >= 0 ) {

		if ( functions [ static_cast < size_t > ( slots [ slot ] ) ] == function )
			return static_cast < int32_t > ( slot );

		slot = ( slot + 1 ) & mask;

	}

	return static_cast < int32_t > ( slot );

}

void decompiler::derived_store::grow ( ) {

	int32_t size = slots.empty ( ) ? 1024 : slots.count ( ) * 2;

	slots.fill ( static_cast < size_t > ( size ), -1 );

	for ( int32_t i = 0; i < functions.count ( ); i++ ) {

		int32_t slot = slot_of ( functions [ static_cast < size_t > ( i ) ] );

		slots [ static_cast < size_t > ( slot ) ] = i;

	}

}

const wchar_t* decompiler::derived_store::find ( uint64_t function ) const {

	int32_t slot = slot_of ( function );

	if ( slot < 0 || slots [ static_cast < size_t > ( slot ) ] < 0 )
		return nullptr;

	return chars.data ( ) + offsets [ static_cast < size_t > ( slots [ static_cast < size_t > ( slot ) ] ) ];

}

bool decompiler::derived_store::record_text ( uint64_t function, const wchar_t* prototype ) {

	const wchar_t* known = find ( function );

	if ( known && base::same_text ( known, prototype ) )
		return false;

	int32_t start = chars.count ( );

	for ( const wchar_t* at = prototype; *at; at++ )
		chars.push ( *at );

	chars.push ( 0 );

	if ( known ) {

		offsets [ static_cast < size_t > ( slots [ static_cast < size_t > ( slot_of ( function ) ) ] ) ] = start;

		return true;

	}

	if ( ( used + 1 ) * 2 > slots.count ( ) )
		grow ( );

	functions.push ( function );
	offsets.push ( start );
	slots [ static_cast < size_t > ( slot_of ( function ) ) ] = functions.count ( ) - 1;
	used++;

	return true;

}

bool decompiler::header_prototype ( const result& code, base::list < wchar_t >& out ) {

	base::list < wchar_t > header;
	bool spaced = false;

	for ( const line& item : code.lines ) {

		if ( item.length == 1 && code.text [ static_cast < size_t > ( item.text ) ] == L'{' )
			break;

		for ( int32_t k = 0; k < item.length; k++ ) {

			wchar_t c = code.text [ static_cast < size_t > ( item.text + k ) ];

			if ( c == L' ' || c == L'\t' ) {

				spaced = !header.empty ( );

				continue;

			}

			if ( spaced )
				header.push ( L' ' );

			spaced = false;
			header.push ( c );

		}

		spaced = !header.empty ( );

	}

	if ( header.empty ( ) )
		return false;

	header.push ( 0 );

	c_prototype* shape = new c_prototype ( );
	base::writer problem;
	bool parsed = parse_prototype ( header.data ( ), true, *shape, problem );

	if ( parsed ) {

		base::writer text;

		text.add ( shape->result ).add ( L" __fastcall " ).add ( shape->name ).add ( L"(" );

		for ( int32_t j = 0; j < shape->count; j++ )
			text.add ( j ? L", " : L"" ).add ( shape->types [ j ] );

		if ( shape->variadic )
			text.add ( shape->count ? L", ..." : L"..." );

		text.add ( L")" );
		out.clear ( );

		for ( const wchar_t* c = text.text ( ); *c; c++ )
			out.push ( *c );

		out.push ( 0 );

	}

	delete shape;

	return parsed;

}

bool decompiler::derived_store::record ( uint64_t function, const result& code ) {

	base::list < wchar_t > prototype;

	if ( !header_prototype ( code, prototype ) )
		return false;

	return record_text ( function, prototype.data ( ) );

}

void decompiler::derived_store::clear ( ) {

	functions.clear ( );
	offsets.clear ( );
	chars.clear ( );
	slots.clear ( );
	used = 0;

}

int32_t decompiler::derived_store::count ( ) const {

	return used;

}
