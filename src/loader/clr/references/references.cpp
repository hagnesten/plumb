#include "loader/clr/references/references.h"
#include "loader/binary/binary.h"
#include "platform/files/files.h"

platform::lock loader::clr::reference_guard;

bool loader::clr::same_utf8 ( const char* a, const char* b ) {

	if ( !a || !b )
		return false;

	while ( *a && *a == *b ) {

		a++;
		b++;

	}

	return *a == *b;

}

void loader::clr::release_references ( const model& source ) {

	reference_cache* cache = source.references;

	if ( !cache )
		return;

	source.references = nullptr;

	for ( linked_file& item : cache->files ) {

		if ( !item.file )
			continue;

		item.file->close ( );
		delete item.file;
		item.file = nullptr;

	}

	delete cache;

}

bool loader::clr::try_link ( const wchar_t* folder, int32_t length, const char* name, const wchar_t* extension, binary*& out ) {

	wchar_t path [ 700 ];
	int32_t used = 0;

	out = nullptr;

	for ( int32_t i = 0; i < length && used < 600; i++ )
		path [ used++ ] = folder [ i ];

	if ( used && path [ used - 1 ] != L'\\' && path [ used - 1 ] != L'/' )
		path [ used++ ] = platform::path_separator ( );

	for ( int32_t i = 0; name [ i ] && used < 680; i++ )
		path [ used++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( name [ i ] ) );

	for ( int32_t i = 0; extension [ i ] && used < 698; i++ )
		path [ used++ ] = extension [ i ];

	path [ used ] = 0;

	if ( !platform::exists ( path ) )
		return false;

	binary* made = new binary ( );
	base::writer problem;

	if ( !made->open ( path, problem ) || !made->dotnet ) {

		made->close ( );
		delete made;

		return false;

	}

	out = made;

	return true;

}

const loader::clr::model* loader::clr::linked_model ( const model& source, uint32_t assembly_row ) {

	if ( !assembly_row || assembly_row > source.rows ( table::ASSEMBLY_REF ) )
		return nullptr;

	const char* name = source.string ( source.cell ( table::ASSEMBLY_REF, assembly_row, 6 ) );

	if ( !name [ 0 ] )
		return nullptr;

	if ( source.rows ( table::ASSEMBLY ) && same_utf8 ( source.string ( source.cell ( table::ASSEMBLY, 1, 7 ) ), name ) )
		return &source;

	reference_guard.enter ( );

	if ( !source.references )
		source.references = new reference_cache ( );

	for ( const linked_file& item : source.references->files ) {

		if ( same_utf8 ( item.name, name ) ) {

			const model* found = item.file ? item.file->dotnet : nullptr;

			reference_guard.leave ( );

			return found;

		}

	}

	linked_file& entry = source.references->files.emplace ( );
	int32_t count = 0;

	for ( ; name [ count ] && count < 255; count++ )
		entry.name [ count ] = name [ count ];

	entry.name [ count ] = 0;

	binary* found = nullptr;
	const wchar_t* path = source.file ? source.file->path.get ( ) : L"";
	int32_t folder = 0;

	for ( int32_t i = 0; path [ i ]; i++ ) {

		if ( path [ i ] == L'\\' || path [ i ] == L'/' )
			folder = i;

	}

	if ( folder > 0 && !try_link ( path, folder, name, L".dll", found ) )
		try_link ( path, folder, name, L".exe", found );

	wchar_t windows [ 300 ];
	int32_t length = platform::environment ( L"WINDIR", windows, 200 );
	uint32_t major = source.cell ( table::ASSEMBLY_REF, assembly_row, 0 );
	const wchar_t* subfolders [ 6 ] = { L"\\Microsoft.NET\\Framework64\\v4.0.30319", L"\\Microsoft.NET\\Framework64\\v4.0.30319\\WPF", L"\\Microsoft.NET\\Framework64\\v4.0.30319\\Facades", L"\\Microsoft.NET\\Framework64\\v2.0.50727", L"\\Microsoft.NET\\Framework\\v4.0.30319", L"\\Microsoft.NET\\Framework\\v2.0.50727" };

	for ( int32_t k = 0; k < 6 && !found && length > 0; k++ ) {

		int32_t pick = major && major < 4 ? ( k == 0 ? 3 : ( k == 3 ? 0 : k ) ) : k;
		wchar_t folder_path [ 400 ];
		int32_t used = 0;

		for ( int32_t i = 0; i < length && used < 300; i++ )
			folder_path [ used++ ] = windows [ i ];

		for ( int32_t i = 0; subfolders [ pick ] [ i ] && used < 398; i++ )
			folder_path [ used++ ] = subfolders [ pick ] [ i ];

		folder_path [ used ] = 0;
		try_link ( folder_path, used, name, L".dll", found );

	}

	source.references->files.back ( ).file = found;
	reference_guard.leave ( );

	return found ? found->dotnet : nullptr;

}

bool loader::clr::names_of ( const model& source, uint32_t token, type_names& out ) {

	uint32_t row = token & 0xFFFFFF;

	out = type_names ( );

	if ( ( token >> 24 ) == static_cast < uint32_t > ( table::TYPE_DEF ) ) {

		if ( !row || row > static_cast < uint32_t > ( source.types.count ( ) ) )
			return false;

		const type_info& item = source.types [ row - 1 ];

		out.space = source.string ( item.space );
		out.name = source.string ( item.name );
		out.outer = item.enclosing >= 0 ? ( static_cast < uint32_t > ( table::TYPE_DEF ) << 24 ) | static_cast < uint32_t > ( item.enclosing + 1 ) : 0;

		return true;

	}

	if ( ( token >> 24 ) == static_cast < uint32_t > ( table::TYPE_REF ) ) {

		if ( !row || row > source.rows ( table::TYPE_REF ) )
			return false;

		uint32_t scope = source.decode_coded ( coded::RESOLUTION_SCOPE, source.cell ( table::TYPE_REF, row, 0 ) );

		out.name = source.string ( source.cell ( table::TYPE_REF, row, 1 ) );
		out.space = source.string ( source.cell ( table::TYPE_REF, row, 2 ) );
		out.outer = ( scope >> 24 ) == static_cast < uint32_t > ( table::TYPE_REF ) ? scope : 0;

		return true;

	}

	return false;

}

bool loader::clr::same_type_name ( const model& a, uint32_t first, const model& b, uint32_t second, int32_t depth ) {

	type_names left;
	type_names right;

	if ( depth > 16 || !names_of ( a, first, left ) || !names_of ( b, second, right ) )
		return false;

	if ( !same_utf8 ( left.name, right.name ) )
		return false;

	if ( !left.outer && !right.outer )
		return same_utf8 ( left.space, right.space );

	if ( !left.outer || !right.outer )
		return false;

	return same_type_name ( a, left.outer, b, right.outer, depth + 1 );

}

int32_t loader::clr::find_type_def ( const model& source, const char* space, const char* name, int32_t enclosing ) {

	for ( int32_t t = 0; t < source.types.count ( ); t++ ) {

		const type_info& item = source.types [ static_cast < size_t > ( t ) ];

		if ( item.enclosing != enclosing || !same_utf8 ( source.string ( item.name ), name ) )
			continue;

		if ( enclosing >= 0 || same_utf8 ( source.string ( item.space ), space ) )
			return t;

	}

	return -1;

}

loader::clr::type_handle loader::clr::forwarded_type ( const model& source, const char* space, const char* name, int32_t depth ) {

	type_handle made;

	if ( depth > 8 )
		return made;

	for ( uint32_t r = 1; r <= source.rows ( table::EXPORTED_TYPE ); r++ ) {

		if ( !same_utf8 ( source.string ( source.cell ( table::EXPORTED_TYPE, r, 2 ) ), name ) || !same_utf8 ( source.string ( source.cell ( table::EXPORTED_TYPE, r, 3 ) ), space ) )
			continue;

		uint32_t target = source.decode_coded ( coded::IMPLEMENTATION, source.cell ( table::EXPORTED_TYPE, r, 4 ) );

		if ( ( target >> 24 ) != static_cast < uint32_t > ( table::ASSEMBLY_REF ) )
			return made;

		const model* next = linked_model ( source, target & 0xFFFFFF );

		if ( !next || next == &source )
			return made;

		int32_t found = find_type_def ( *next, space, name, -1 );

		if ( found >= 0 ) {

			made.owner = next;
			made.type = found;

			return made;

		}

		return forwarded_type ( *next, space, name, depth + 1 );

	}

	return made;

}

loader::clr::type_handle loader::clr::resolve_type ( const model& source, uint32_t token, int32_t depth ) {

	type_handle made;
	uint32_t kind = token >> 24;
	uint32_t row = token & 0xFFFFFF;

	if ( depth > 16 || !row )
		return made;

	if ( kind == static_cast < uint32_t > ( table::TYPE_DEF ) ) {

		if ( row <= static_cast < uint32_t > ( source.types.count ( ) ) ) {

			made.owner = &source;
			made.type = static_cast < int32_t > ( row - 1 );

		}

		return made;

	}

	if ( kind == static_cast < uint32_t > ( table::TYPE_SPEC ) ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;
		bool ok = true;

		if ( !source.blob ( source.cell ( table::TYPE_SPEC, row, 0 ), at, length ) || length < 3 || at [ 0 ] != 0x15 )
			return made;

		const uint8_t* end = at + length;

		at += 2;

		uint32_t value = compressed ( at, end, ok );
		uint32_t tags [ 3 ] = { 0x02, 0x01, 0x1B };

		if ( !ok || ( value & 3 ) > 2 )
			return made;

		return resolve_type ( source, ( tags [ value & 3 ] << 24 ) | ( value >> 2 ), depth + 1 );

	}

	if ( kind != static_cast < uint32_t > ( table::TYPE_REF ) || row > source.rows ( table::TYPE_REF ) )
		return made;

	uint32_t scope = source.decode_coded ( coded::RESOLUTION_SCOPE, source.cell ( table::TYPE_REF, row, 0 ) );
	const char* name = source.string ( source.cell ( table::TYPE_REF, row, 1 ) );
	const char* space = source.string ( source.cell ( table::TYPE_REF, row, 2 ) );
	uint32_t scope_kind = scope >> 24;

	if ( scope_kind == static_cast < uint32_t > ( table::TYPE_REF ) ) {

		type_handle outer = resolve_type ( source, scope, depth + 1 );

		if ( outer.owner ) {

			made.type = find_type_def ( *outer.owner, space, name, outer.type );
			made.owner = made.type >= 0 ? outer.owner : nullptr;

		}

		return made;

	}

	if ( scope_kind == static_cast < uint32_t > ( table::ASSEMBLY_REF ) ) {

		const model* next = linked_model ( source, scope & 0xFFFFFF );

		if ( !next )
			return made;

		made.type = find_type_def ( *next, space, name, -1 );

		if ( made.type >= 0 ) {

			made.owner = next;

			return made;

		}

		return forwarded_type ( *next, space, name, 0 );

	}

	if ( !scope || scope_kind == static_cast < uint32_t > ( table::MODULE ) ) {

		made.type = find_type_def ( source, space, name, -1 );
		made.owner = made.type >= 0 ? &source : nullptr;

	}

	return made;

}

bool loader::clr::same_type ( const model& a, const uint8_t*& first, const uint8_t* first_end, const model& b, const uint8_t*& second, const uint8_t* second_end, int32_t depth ) {

	bool ok = true;

	if ( depth > 32 || first >= first_end || second >= second_end )
		return false;

	uint8_t left = *first++;
	uint8_t right = *second++;
	uint32_t tags [ 3 ] = { 0x02, 0x01, 0x1B };

	if ( left != right )
		return false;

	auto token_pair = [ & ] ( ) {

		uint32_t x = compressed ( first, first_end, ok );
		uint32_t y = compressed ( second, second_end, ok );

		if ( !ok || ( x & 3 ) > 2 || ( y & 3 ) > 2 )
			return false;

		uint32_t one = ( tags [ x & 3 ] << 24 ) | ( x >> 2 );
		uint32_t two = ( tags [ y & 3 ] << 24 ) | ( y >> 2 );

		if ( ( one >> 24 ) == 0x1B || ( two >> 24 ) == 0x1B ) {

			const uint8_t* p = nullptr;
			const uint8_t* q = nullptr;
			uint32_t pl = 0;
			uint32_t ql = 0;

			if ( ( one >> 24 ) != ( two >> 24 ) || !a.blob ( a.cell ( table::TYPE_SPEC, one & 0xFFFFFF, 0 ), p, pl ) || !b.blob ( b.cell ( table::TYPE_SPEC, two & 0xFFFFFF, 0 ), q, ql ) )
				return false;

			return same_type ( a, p, p + pl, b, q, q + ql, depth + 1 );

		}

		return same_type_name ( a, one, b, two, 0 );

	};

	switch ( left ) {

		case 0x0F:
		case 0x10:
		case 0x1D:
		case 0x45:
			return same_type ( a, first, first_end, b, second, second_end, depth + 1 );

		case 0x11:
		case 0x12:
			return token_pair ( );

		case 0x13:
		case 0x1E:
			return compressed ( first, first_end, ok ) == compressed ( second, second_end, ok ) && ok;

		case 0x15: {

			if ( first >= first_end || second >= second_end || *first != *second )
				return false;

			first++;
			second++;

			if ( !token_pair ( ) )
				return false;

			uint32_t count = compressed ( first, first_end, ok );

			if ( !ok || count != compressed ( second, second_end, ok ) || !ok )
				return false;

			for ( uint32_t i = 0; i < count; i++ ) {

				if ( !same_type ( a, first, first_end, b, second, second_end, depth + 1 ) )
					return false;

			}

			return true;

		}

		case 0x14: {

			if ( !same_type ( a, first, first_end, b, second, second_end, depth + 1 ) )
				return false;

			uint32_t rank = compressed ( first, first_end, ok );

			if ( !ok || rank != compressed ( second, second_end, ok ) )
				return false;

			for ( int32_t part = 0; part < 2; part++ ) {

				uint32_t count = compressed ( first, first_end, ok );

				if ( !ok || count != compressed ( second, second_end, ok ) )
					return false;

				for ( uint32_t i = 0; i < count && ok; i++ ) {

					if ( compressed ( first, first_end, ok ) != compressed ( second, second_end, ok ) )
						return false;

				}

			}

			return ok;

		}

		case 0x1F:
		case 0x20:
			return token_pair ( ) && same_type ( a, first, first_end, b, second, second_end, depth + 1 );

		case 0x1B: {

			if ( first >= first_end || second >= second_end || *first != *second )
				return false;

			uint8_t convention = *first++;

			second++;

			if ( convention & 0x10 ) {

				if ( compressed ( first, first_end, ok ) != compressed ( second, second_end, ok ) )
					return false;

			}

			uint32_t count = compressed ( first, first_end, ok );

			if ( !ok || count != compressed ( second, second_end, ok ) )
				return false;

			for ( uint32_t i = 0; i <= count; i++ ) {

				if ( !same_type ( a, first, first_end, b, second, second_end, depth + 1 ) )
					return false;

			}

			return true;

		}

		default:
			return true;

	}

}

bool loader::clr::same_signature ( const model& a, uint32_t first, const model& b, uint32_t second ) {

	const uint8_t* p = nullptr;
	const uint8_t* q = nullptr;
	uint32_t pl = 0;
	uint32_t ql = 0;
	bool ok = true;

	if ( !a.blob ( first, p, pl ) || !b.blob ( second, q, ql ) || !pl || !ql )
		return false;

	const uint8_t* pe = p + pl;
	const uint8_t* qe = q + ql;
	uint8_t left = *p++;
	uint8_t right = *q++;

	if ( ( left & 0x1F ) != ( right & 0x1F ) || ( left & 0x20 ) != ( right & 0x20 ) )
		return false;

	if ( left & 0x10 ) {

		if ( compressed ( p, pe, ok ) != compressed ( q, qe, ok ) )
			return false;

	}

	uint32_t count = compressed ( p, pe, ok );

	if ( !ok || count != compressed ( q, qe, ok ) || !ok )
		return false;

	for ( uint32_t i = 0; i <= count; i++ ) {

		if ( p < pe && *p == 0x41 )
			break;

		if ( !same_type ( a, p, pe, b, q, qe, 0 ) )
			return false;

	}

	return true;

}

int32_t loader::clr::method_in_type ( const model& owner, int32_t type, const char* name, const model& source, uint32_t signature, int32_t depth ) {

	if ( type < 0 || type >= owner.types.count ( ) || depth > 12 )
		return -1;

	const type_info& item = owner.types [ static_cast < size_t > ( type ) ];

	for ( int32_t m = 0; m < owner.methods.count ( ); m++ ) {

		const method_info& method = owner.methods [ static_cast < size_t > ( m ) ];

		if ( method.owner == type && same_utf8 ( owner.string ( method.name ), name ) && same_signature ( owner, method.signature, source, signature ) )
			return m;

	}

	uint32_t value = item.extends;
	uint32_t tags [ 3 ] = { 0x02, 0x01, 0x1B };

	if ( !value || ( value & 3 ) > 2 || same_utf8 ( name, ".ctor" ) )
		return -1;

	type_handle parent = resolve_type ( owner, ( tags [ value & 3 ] << 24 ) | ( value >> 2 ), 0 );

	if ( !parent.owner )
		return -1;

	int32_t found = method_in_type ( *parent.owner, parent.type, name, source, signature, depth + 1 );

	return found;

}

int32_t loader::clr::typed_method ( const model& owner, int32_t type, const char* name, const model& source, uint32_t signature ) {

	if ( type < 0 || type >= owner.types.count ( ) )
		return -1;

	const type_info& item = owner.types [ static_cast < size_t > ( type ) ];

	if ( !owner.rows ( table::METHOD_PTR ) ) {

		for ( uint32_t k = item.first_method; k && k < item.method_end && k <= static_cast < uint32_t > ( owner.methods.count ( ) ); k++ ) {

			const method_info& method = owner.methods [ k - 1 ];

			if ( method.owner == type && same_utf8 ( owner.string ( method.name ), name ) && same_signature ( owner, method.signature, source, signature ) )
				return static_cast < int32_t > ( k - 1 );

		}

		return -1;

	}

	for ( int32_t m = 0; m < owner.methods.count ( ); m++ ) {

		const method_info& method = owner.methods [ static_cast < size_t > ( m ) ];

		if ( method.owner == type && same_utf8 ( owner.string ( method.name ), name ) && same_signature ( owner, method.signature, source, signature ) )
			return m;

	}

	return -1;

}

bool loader::clr::local_parent ( const model& source, uint32_t token ) {

	if ( ( token >> 24 ) == static_cast < uint32_t > ( table::METHOD_SPEC ) )
		token = source.decode_coded ( coded::METHOD_DEF_OR_REF, source.cell ( table::METHOD_SPEC, token & 0xFFFFFF, 0 ) );

	if ( ( token >> 24 ) != static_cast < uint32_t > ( table::MEMBER_REF ) )
		return false;

	uint32_t parent = source.decode_coded ( coded::MEMBER_REF_PARENT, source.cell ( table::MEMBER_REF, token & 0xFFFFFF, 0 ) );

	for ( int32_t guard = 0; guard < 8; guard++ ) {

		uint32_t kind = parent >> 24;

		if ( kind == static_cast < uint32_t > ( table::TYPE_DEF ) || kind == static_cast < uint32_t > ( table::METHOD_DEF ) )
			return true;

		if ( kind == static_cast < uint32_t > ( table::TYPE_SPEC ) ) {

			const uint8_t* at = nullptr;
			uint32_t length = 0;
			bool ok = true;

			if ( !source.blob ( source.cell ( table::TYPE_SPEC, parent & 0xFFFFFF, 0 ), at, length ) || length < 3 || at [ 0 ] != 0x15 )
				return false;

			const uint8_t* end = at + length;

			at += 2;

			uint32_t value = compressed ( at, end, ok );
			uint32_t tags [ 3 ] = { 0x02, 0x01, 0x1B };

			if ( !ok || ( value & 3 ) > 1 )
				return false;

			parent = ( tags [ value & 3 ] << 24 ) | ( value >> 2 );

			continue;

		}

		if ( kind != static_cast < uint32_t > ( table::TYPE_REF ) )
			return false;

		uint32_t scope = source.decode_coded ( coded::RESOLUTION_SCOPE, source.cell ( table::TYPE_REF, parent & 0xFFFFFF, 0 ) );

		if ( !scope || ( scope >> 24 ) == static_cast < uint32_t > ( table::MODULE ) )
			return true;

		if ( ( scope >> 24 ) == static_cast < uint32_t > ( table::TYPE_REF ) ) {

			parent = scope;

			continue;

		}

		if ( ( scope >> 24 ) != static_cast < uint32_t > ( table::ASSEMBLY_REF ) || !source.rows ( table::ASSEMBLY ) )
			return false;

		return same_utf8 ( source.string ( source.cell ( table::ASSEMBLY_REF, scope & 0xFFFFFF, 6 ) ), source.string ( source.cell ( table::ASSEMBLY, 1, 7 ) ) );

	}

	return false;

}

int32_t loader::clr::local_method ( const model& source, uint32_t token ) {

	if ( !local_parent ( source, token ) )
		return -1;

	const model* owner = nullptr;
	int32_t found = resolve_method ( source, token, owner );

	return owner == &source ? found : -1;

}

int32_t loader::clr::resolve_method ( const model& source, uint32_t token, const model*& owner ) {

	uint32_t kind = token >> 24;
	uint32_t row = token & 0xFFFFFF;

	owner = nullptr;

	if ( kind == static_cast < uint32_t > ( table::METHOD_DEF ) ) {

		int32_t index = source.method_row ( row );

		owner = index >= 0 ? &source : nullptr;

		return index;

	}

	if ( kind == static_cast < uint32_t > ( table::METHOD_SPEC ) ) {

		uint32_t inner = source.decode_coded ( coded::METHOD_DEF_OR_REF, source.cell ( table::METHOD_SPEC, row, 0 ) );

		if ( !inner || ( inner >> 24 ) == static_cast < uint32_t > ( table::METHOD_SPEC ) )
			return -1;

		return resolve_method ( source, inner, owner );

	}

	if ( kind != static_cast < uint32_t > ( table::MEMBER_REF ) || !row || row > source.rows ( table::MEMBER_REF ) )
		return -1;

	uint32_t parent = source.decode_coded ( coded::MEMBER_REF_PARENT, source.cell ( table::MEMBER_REF, row, 0 ) );
	const char* name = source.string ( source.cell ( table::MEMBER_REF, row, 1 ) );
	uint32_t signature = source.cell ( table::MEMBER_REF, row, 2 );
	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( !source.blob ( signature, at, length ) || !length || at [ 0 ] == 0x06 )
		return -1;

	if ( ( parent >> 24 ) == static_cast < uint32_t > ( table::METHOD_DEF ) ) {

		int32_t index = source.method_row ( parent & 0xFFFFFF );

		owner = index >= 0 ? &source : nullptr;

		return index;

	}

	type_handle handle = resolve_type ( source, parent, 0 );

	if ( !handle.owner )
		return -1;

	int32_t found = -1;
	const model* where = handle.owner;

	found = typed_method ( *where, handle.type, name, source, signature );

	if ( found < 0 ) {

		const type_info& item = where->types [ static_cast < size_t > ( handle.type ) ];
		uint32_t value = item.extends;
		uint32_t tags [ 3 ] = { 0x02, 0x01, 0x1B };

		for ( int32_t guard = 0; found < 0 && value && ( value & 3 ) <= 2 && guard < 12 && !same_utf8 ( name, ".ctor" ); guard++ ) {

			type_handle up = resolve_type ( *where, ( tags [ value & 3 ] << 24 ) | ( value >> 2 ), 0 );

			if ( !up.owner )
				break;

			where = up.owner;
			found = typed_method ( *where, up.type, name, source, signature );
			value = where->types [ static_cast < size_t > ( up.type ) ].extends;

		}

	}

	owner = found >= 0 ? where : nullptr;

	return found;

}

uint32_t loader::clr::parameter_flags ( const model& source, int32_t method, int32_t sequence ) {

	if ( method < 0 || method >= source.methods.count ( ) )
		return 0;

	uint32_t row = static_cast < uint32_t > ( method + 1 );
	uint32_t first = source.cell ( table::METHOD_DEF, row, 5 );
	uint32_t last = row < source.rows ( table::METHOD_DEF ) ? source.cell ( table::METHOD_DEF, row + 1, 5 ) : source.rows ( table::PARAM ) + 1;

	for ( uint32_t r = first; r && r < last && r <= source.rows ( table::PARAM ); r++ ) {

		if ( static_cast < int32_t > ( source.cell ( table::PARAM, r, 1 ) ) == sequence )
			return source.cell ( table::PARAM, r, 0 ) | 0x80000000u;

	}

	return 0x80000000u;

}

bool loader::clr::extends_named ( const model& source, uint32_t token, const char* space, const char* name, int32_t depth ) {

	type_handle handle = resolve_type ( source, token, 0 );

	if ( !handle.owner || depth > 12 )
		return false;

	const model& where = *handle.owner;
	const type_info& item = where.types [ static_cast < size_t > ( handle.type ) ];
	uint32_t value = item.extends;
	uint32_t tags [ 3 ] = { 0x02, 0x01, 0x1B };

	if ( !value || ( value & 3 ) > 2 )
		return false;

	uint32_t parent = ( tags [ value & 3 ] << 24 ) | ( value >> 2 );
	type_names names;

	if ( names_of ( where, parent, names ) && !names.outer && same_utf8 ( names.space, space ) && same_utf8 ( names.name, name ) )
		return true;

	return extends_named ( where, parent, space, name, depth + 1 );

}

bool loader::clr::is_delegate ( const model& source, uint32_t token ) {

	return extends_named ( source, token, "System", "MulticastDelegate", 0 );

}

bool loader::clr::enum_underlying ( const model& source, uint32_t token, uint8_t& element ) {

	type_handle handle = resolve_type ( source, token, 0 );

	element = 0x08;

	if ( !handle.owner )
		return false;

	const model& where = *handle.owner;

	for ( const field_info& item : where.fields ) {

		const uint8_t* at = nullptr;
		uint32_t length = 0;

		if ( item.owner != handle.type || ( item.flags & 0x10 ) || !where.blob ( item.signature, at, length ) || length < 2 || at [ 0 ] != 0x06 )
			continue;

		element = at [ 1 ];

		return true;

	}

	return false;

}
