#include "decompiler/typebank/bank/bank.h"
#include "platform/embedded/embedded.h"
#include "typelib/printer/printer.h"
#include "typelib/serialize/serialize.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "platform/process/process.h"
#include "platform/files/files.h"

decompiler::type_bank* decompiler::current_bank = nullptr;

int32_t decompiler::bank_text ( type_bank& bank, const char* text, int32_t length ) {

	int32_t at = bank.chars.count ( );

	for ( int32_t i = 0; text && ( length < 0 ? text [ i ] != 0 : i < length ); i++ )
		bank.chars.push ( static_cast < wchar_t > ( static_cast < uint8_t > ( text [ i ] ) ) );

	bank.chars.push ( 0 );

	return at;

}

int32_t decompiler::bank_wide ( type_bank& bank, const wchar_t* text ) {

	int32_t at = bank.chars.count ( );

	for ( ; text && *text; text++ )
		bank.chars.push ( *text );

	bank.chars.push ( 0 );

	return at;

}

int32_t decompiler::bank_intern ( type_bank& bank, const char* text, int32_t length ) {

	if ( length < 0 )
		length = text ? static_cast < int32_t > ( base::text_length ( text ) ) : 0;

	if ( bank.interned.empty ( ) || bank.interned_used * 2 >= bank.interned.count ( ) ) {

		base::list < int32_t > old = base::move ( bank.interned );
		int32_t size = old.empty ( ) ? 65536 : old.count ( ) * 2;

		bank.interned.fill ( static_cast < size_t > ( size ), -1 );
		bank.interned_used = 0;

		for ( int32_t offset : old ) {

			if ( offset < 0 )
				continue;

			uint32_t hash = 2166136261u;

			for ( const wchar_t* at = bank.chars.data ( ) + offset; *at; at++ )
				hash = ( hash ^ static_cast < uint32_t > ( *at ) ) * 16777619u;

			uint32_t slot = hash & static_cast < uint32_t > ( size - 1 );

			while ( bank.interned [ slot ] >= 0 )
				slot = ( slot + 1 ) & static_cast < uint32_t > ( size - 1 );

			bank.interned [ slot ] = offset;
			bank.interned_used++;

		}

	}

	uint32_t hash = 2166136261u;

	for ( int32_t i = 0; i < length; i++ )
		hash = ( hash ^ static_cast < uint32_t > ( static_cast < uint8_t > ( text [ i ] ) ) ) * 16777619u;

	uint32_t mask = static_cast < uint32_t > ( bank.interned.count ( ) - 1 );
	uint32_t slot = hash & mask;

	while ( bank.interned [ slot ] >= 0 ) {

		const wchar_t* existing = bank.chars.data ( ) + bank.interned [ slot ];
		int32_t k = 0;

		while ( k < length && existing [ k ] == static_cast < wchar_t > ( static_cast < uint8_t > ( text [ k ] ) ) )
			k++;

		if ( k == length && !existing [ k ] )
			return bank.interned [ slot ];

		slot = ( slot + 1 ) & mask;

	}

	int32_t offset = bank_text ( bank, text, length );

	bank.interned [ slot ] = offset;
	bank.interned_used++;

	return offset;

}

const wchar_t* decompiler::bank_at ( const type_bank& bank, int32_t offset ) {

	return offset >= 0 && offset < bank.chars.count ( ) ? bank.chars.data ( ) + offset : nullptr;

}

int32_t decompiler::compare_wide ( const wchar_t* a, const wchar_t* b, int32_t b_length ) {

	for ( int32_t i = 0; i < b_length; i++ ) {

		if ( a [ i ] != b [ i ] )
			return a [ i ] < b [ i ] ? -1 : 1;

		if ( !a [ i ] )
			return -1;

	}

	return a [ b_length ] ? 1 : 0;

}

void decompiler::render_prototype ( const typelib::store& db, int32_t function, base::list < char >& out ) {

	const typelib::function_entry& entry = db.functions [ static_cast < size_t > ( function ) ];
	int32_t type = entry.type;

	while ( type >= 0 && ( db.types [ static_cast < size_t > ( type ) ].kind == typelib::type_kind::TYPEDEF || db.types [ static_cast < size_t > ( type ) ].kind == typelib::type_kind::QUALIFIED ) )
		type = db.types [ static_cast < size_t > ( type ) ].target;

	if ( type < 0 || db.types [ static_cast < size_t > ( type ) ].kind != typelib::type_kind::FUNCTION ) {

		typelib::function_text ( db, function, out );

		return;

	}

	const typelib::type_entry& shape = db.types [ static_cast < size_t > ( type ) ];
	base::list < char > result;

	typelib::type_text ( db, shape.target, "", result );

	while ( result.count ( ) && result [ static_cast < size_t > ( result.count ( ) - 1 ) ] == ' ' )
		result.pop ( );

	for ( char c : result )
		out.push ( c );

	typelib::append_text ( out, shape.call == typelib::convention::STDCALL_CONV ? " __stdcall " : ( shape.call == typelib::convention::FASTCALL_CONV ? " __fastcall " : ( shape.call == typelib::convention::THISCALL_CONV ? " __thiscall " : " __cdecl " ) ) );
	typelib::append_text ( out, db.name_of ( entry.name ) );
	out.push ( '(' );

	for ( int32_t i = 0; i < shape.count; i++ ) {

		const typelib::param_entry& param = db.params [ static_cast < size_t > ( shape.first + i ) ];

		if ( i )
			typelib::append_text ( out, ", " );

		const char* name = param.name ? db.name_of ( param.name ) : "";

		if ( name [ 0 ] == '_' && ( ( name [ 1 ] >= 'A' && name [ 1 ] <= 'Z' ) || ( name [ 1 ] >= 'a' && name [ 1 ] <= 'z' ) ) )
			name++;

		if ( name [ 0 ] == 'D' && name [ 1 ] == 's' && name [ 2 ] == 't' && !name [ 3 ] )
			name = "";

		typelib::type_text ( db, param.type, name, out );

	}

	if ( shape.flags & typelib::TYPE_VARIADIC )
		typelib::append_text ( out, shape.count ? ", ..." : "..." );

	out.push ( ')' );

}

void decompiler::flatten_record ( type_bank& bank, int32_t record, int64_t base, const char* prefix, int32_t depth ) {

	const typelib::store& db = bank.db;
	const typelib::type_entry& entry = db.types [ static_cast < size_t > ( record ) ];

	for ( int32_t i = 0; i < entry.count; i++ ) {

		const typelib::field_entry& item = db.fields [ static_cast < size_t > ( entry.first + i ) ];

		if ( item.flags & typelib::FIELD_BITFIELD )
			continue;

		int32_t stripped = db.strip ( item.type );
		int64_t offset = base + item.offset;

		if ( !item.name ) {

			if ( stripped >= 0 && db.is_record ( stripped ) )
				flatten_record ( bank, stripped, offset, prefix, depth );

			continue;

		}

		base::list < char > name;

		typelib::append_text ( name, prefix );
		typelib::append_text ( name, db.name_of ( item.name ) );

		slot_field& field = bank.shape_fields.emplace ( );

		field.offset = static_cast < int32_t > ( offset );
		field.count = 1;
		field.size = static_cast < int32_t > ( db.size_of ( item.type ) );

		if ( stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == typelib::type_kind::ARRAY ) {

			const typelib::type_entry& array = db.types [ static_cast < size_t > ( stripped ) ];
			int64_t element = db.size_of ( array.target );

			if ( element > 0 && array.length > 0 ) {

				field.size = static_cast < int32_t > ( element );
				field.count = static_cast < int32_t > ( array.length );

			}

		}

		bank.field_names.push ( bank_intern ( bank, name.data ( ), name.count ( ) ) );

		if ( field.size <= 0 ) {

			bank.shape_fields.pop ( );
			bank.field_names.pop ( );

			continue;

		}

		if ( depth < 2 && field.count == 1 && stripped >= 0 && db.is_record ( stripped ) ) {

			name.push ( '.' );
			name.push ( 0 );
			flatten_record ( bank, stripped, offset, name.data ( ), depth + 1 );

		}

	}

}

void decompiler::collect_members ( type_bank& bank, int32_t record, int64_t base, const char* owner, const char* prefix, int32_t depth ) {

	const typelib::store& db = bank.db;
	const typelib::type_entry& entry = db.types [ static_cast < size_t > ( record ) ];

	for ( int32_t i = 0; i < entry.count; i++ ) {

		const typelib::field_entry& item = db.fields [ static_cast < size_t > ( entry.first + i ) ];

		if ( item.flags & typelib::FIELD_BITFIELD )
			continue;

		int32_t stripped = db.strip ( item.type );

		if ( !item.name ) {

			if ( stripped >= 0 && db.is_record ( stripped ) )
				collect_members ( bank, stripped, base + item.offset, owner, prefix, depth );

			continue;

		}

		base::list < char > member_name;

		typelib::append_text ( member_name, prefix );
		typelib::append_text ( member_name, db.name_of ( item.name ) );

		builtin_field& member = bank.members.emplace ( );
		base::list < char > type_name;
		int32_t pointee = -1;
		int64_t size = db.size_of ( item.type );
		int32_t count = 1;

		if ( stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == typelib::type_kind::ARRAY ) {

			const typelib::type_entry& array = db.types [ static_cast < size_t > ( stripped ) ];
			int64_t element = db.size_of ( array.target );

			if ( element > 0 && array.length > 0 ) {

				size = element;
				count = static_cast < int32_t > ( array.length );

			}

			typelib::type_text ( db, array.target, "", type_name );

		} else
			typelib::type_text ( db, item.type, "", type_name );

		while ( type_name.count ( ) && type_name [ static_cast < size_t > ( type_name.count ( ) - 1 ) ] == ' ' )
			type_name.pop ( );

		if ( stripped >= 0 && db.types [ static_cast < size_t > ( stripped ) ].kind == typelib::type_kind::POINTER ) {

			int32_t target = db.strip ( db.types [ static_cast < size_t > ( stripped ) ].target );

			if ( target >= 0 && db.is_record ( target ) && db.types [ static_cast < size_t > ( target ) ].name )
				pointee = bank_intern ( bank, db.name_of ( db.types [ static_cast < size_t > ( target ) ].name ) );

		}

		member.offset = static_cast < int32_t > ( base + item.offset );
		member.size = static_cast < int32_t > ( size > 0 ? size : 1 );
		member.count = count;
		member.record = count == 1 && stripped >= 0 && db.is_record ( stripped );
		bank.member_texts.push ( bank_intern ( bank, owner ) );
		bank.member_texts.push ( bank_intern ( bank, member_name.data ( ), member_name.count ( ) ) );
		bank.member_texts.push ( bank_intern ( bank, type_name.data ( ), type_name.count ( ) ) );
		bank.member_texts.push ( pointee );

		if ( depth < 3 && count == 1 && stripped >= 0 && db.is_record ( stripped ) ) {

			member_name.push ( '.' );
			member_name.push ( 0 );
			collect_members ( bank, stripped, base + item.offset, owner, member_name.data ( ), depth + 1 );

		}

	}

}

bool decompiler::finish_bank ( type_bank& bank ) {

	typelib::store& db = bank.db;
	base::list < char > text;

	bank.chars.clear ( );
	bank.prototypes.clear ( );
	bank.shape_fields.clear ( );
	bank.shapes.clear ( );
	bank.shape_ranges.clear ( );
	bank.shape_names.clear ( );
	bank.members.clear ( );
	bank.member_ranges.clear ( );
	bank.field_names.clear ( );
	bank.member_texts.clear ( );
	bank.shape_of_type.fill ( static_cast < size_t > ( db.types.count ( ) ), -1 );
	bank.member_of_type.fill ( static_cast < size_t > ( db.types.count ( ) ), -1 );
	bank.interned.clear ( );
	bank.interned_used = 0;

	for ( int32_t i = 0; i < db.functions.count ( ); i++ ) {

		if ( !db.functions [ static_cast < size_t > ( i ) ].name )
			continue;

		bank_prototype& item = bank.prototypes.emplace ( );

		text.clear ( );
		render_prototype ( db, i, text );
		item.name = bank_text ( bank, db.name_of ( db.functions [ static_cast < size_t > ( i ) ].name ) );
		item.text = bank_text ( bank, text.data ( ), text.count ( ) );

	}

	for ( int32_t type = 0; type < db.types.count ( ); type++ ) {

		const typelib::type_entry& entry = db.types [ static_cast < size_t > ( type ) ];

		if ( ( entry.kind != typelib::type_kind::STRUCTURE && entry.kind != typelib::type_kind::UNIFIED ) || !( entry.flags & typelib::TYPE_COMPLETE ) || entry.size <= 0 || !entry.count )
			continue;

		text.clear ( );
		typelib::base_text ( db, type, text );

		bool anonymous = !entry.name;
		bank_range& shape_range = bank.shape_ranges.emplace ( );
		slot_struct& shape = bank.shapes.emplace ( );

		shape.size = static_cast < int32_t > ( entry.size );
		shape_range.first = bank.shape_fields.count ( );
		flatten_record ( bank, type, 0, "", 0 );
		shape_range.count = bank.shape_fields.count ( ) - shape_range.first;
		bank.shape_names.push ( anonymous ? -1 : bank_intern ( bank, text.data ( ), text.count ( ) ) );
		bank.shape_of_type [ static_cast < size_t > ( type ) ] = bank.shapes.count ( ) - 1;

		bank_range& member_range = bank.member_ranges.emplace ( );

		member_range.first = bank.members.count ( );
		collect_members ( bank, type, 0, entry.name ? db.name_of ( entry.name ) : "", "", 0 );
		member_range.count = bank.members.count ( ) - member_range.first;
		bank.member_of_type [ static_cast < size_t > ( type ) ] = bank.member_ranges.count ( ) - 1;

	}

	bank.alias_of_type.fill ( static_cast < size_t > ( db.types.count ( ) ), -1 );

	for ( int32_t type = 0; type < db.types.count ( ); type++ ) {

		const typelib::type_entry& entry = db.types [ static_cast < size_t > ( type ) ];

		if ( entry.kind != typelib::type_kind::TYPEDEF || !entry.name )
			continue;

		int32_t record = db.strip ( type );

		if ( record < 0 || bank.shape_of_type [ static_cast < size_t > ( record ) ] < 0 )
			continue;

		int32_t original = bank.shape_of_type [ static_cast < size_t > ( record ) ];
		bank_range range = bank.shape_ranges [ static_cast < size_t > ( original ) ];
		slot_struct copy = bank.shapes [ static_cast < size_t > ( original ) ];

		bank.shape_ranges.push ( range );
		bank.shapes.push ( copy );
		bank.shape_names.push ( bank_intern ( bank, db.name_of ( entry.name ) ) );
		bank.alias_of_type [ static_cast < size_t > ( type ) ] = bank.shapes.count ( ) - 1;

	}

	for ( int32_t i = 0; i < bank.shape_fields.count ( ); i++ )
		bank.shape_fields [ static_cast < size_t > ( i ) ].name = bank_at ( bank, bank.field_names [ static_cast < size_t > ( i ) ] );

	for ( int32_t i = 0; i < bank.shapes.count ( ); i++ ) {

		slot_struct& shape = bank.shapes [ static_cast < size_t > ( i ) ];
		const bank_range& range = bank.shape_ranges [ static_cast < size_t > ( i ) ];

		shape.type = bank_at ( bank, bank.shape_names [ static_cast < size_t > ( i ) ] );
		shape.fields = range.count ? &bank.shape_fields [ static_cast < size_t > ( range.first ) ] : nullptr;
		shape.field_count = range.count;

	}

	for ( int32_t i = 0; i < bank.members.count ( ); i++ ) {

		builtin_field& member = bank.members [ static_cast < size_t > ( i ) ];
		size_t at = static_cast < size_t > ( i ) * 4;

		member.owner = bank_at ( bank, bank.member_texts [ at ] );
		member.name = bank_at ( bank, bank.member_texts [ at + 1 ] );
		member.type = bank_at ( bank, bank.member_texts [ at + 2 ] );
		member.pointee = bank_at ( bank, bank.member_texts [ at + 3 ] );

	}

	const wchar_t* chars = bank.chars.data ( );

	base::sort ( bank.prototypes.data ( ), bank.prototypes.count ( ), [ chars ] ( const bank_prototype& a, const bank_prototype& b ) {

		const wchar_t* x = chars + a.name;
		const wchar_t* y = chars + b.name;

		while ( *x && *x == *y ) {

			x++;
			y++;

		}

		return *x < *y;

	} );

	bank.ready = true;

	return true;

}

bool decompiler::load_bank ( type_bank& bank, const wchar_t* path ) {

	base::writer problem;

	bank.ready = false;

	if ( !typelib::load_library_file ( path, bank.db, problem ) )
		return false;

	return finish_bank ( bank );

}

bool decompiler::load_bank_data ( type_bank& bank, const uint8_t* data, uint64_t size ) {

	base::writer problem;

	bank.ready = false;

	if ( !typelib::load_library ( data, size, bank.db, problem ) )
		return false;

	return finish_bank ( bank );

}

void decompiler::use_bank ( type_bank* bank ) {

	current_bank = bank && bank->ready ? bank : nullptr;

}

decompiler::type_bank* decompiler::active_bank ( ) {

	return current_bank;

}

bool decompiler::library_path ( typelib::target_kind target, base::list < wchar_t >& out ) {

	wchar_t exe [ 1024 ];
	int32_t length = platform::executable_path ( exe, 1024 );

	if ( length <= 0 )
		return false;

	while ( length > 0 && exe [ length - 1 ] != L'\\' && exe [ length - 1 ] != L'/' )
		length--;

	const wchar_t* const tails [ ] = { L"typelibs/", L"../../../assets/typelibs/" };

	for ( const wchar_t* tail : tails ) {

		out.clear ( );

		for ( int32_t i = 0; i < length; i++ )
			out.push ( exe [ i ] );

		for ( const wchar_t* at = tail; *at; at++ )
			out.push ( *at );

		for ( const char* at = typelib::target_names [ static_cast < int32_t > ( target ) ]; *at; at++ )
			out.push ( static_cast < wchar_t > ( *at ) );

		for ( const wchar_t* at = L".ptl"; *at; at++ )
			out.push ( *at );

		out.push ( 0 );

		if ( platform::exists ( out.data ( ) ) && !platform::is_folder ( out.data ( ) ) )
			return true;

	}

	return false;

}

bool decompiler::use_library ( typelib::target_kind target ) {

	static type_bank* banks [ 2 ] = { };
	static int32_t next = 0;
	static int32_t loaded [ 2 ] = { -1, -1 };

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( banks [ i ] && banks [ i ]->ready && loaded [ i ] == static_cast < int32_t > ( target ) ) {

			use_bank ( banks [ i ] );

			return true;

		}

	}

	base::list < wchar_t > path;
	const uint8_t* data = nullptr;
	uint64_t size = 0;
	bool found = library_path ( target, path );
	bool embedded = !found && platform::embedded_library ( static_cast < int32_t > ( target ), data, size );

	if ( !found && !embedded ) {

		use_bank ( nullptr );

		return false;

	}

	int32_t slot = next;

	next ^= 1;

	if ( banks [ slot ] == current_bank )
		use_bank ( nullptr );

	delete banks [ slot ];
	banks [ slot ] = new type_bank ( );
	loaded [ slot ] = -1;

	if ( embedded ? !load_bank_data ( *banks [ slot ], data, size ) : !load_bank ( *banks [ slot ], path.data ( ) ) ) {

		use_bank ( nullptr );

		return false;

	}

	loaded [ slot ] = static_cast < int32_t > ( target );
	use_bank ( banks [ slot ] );

	return true;

}

void decompiler::drop_library ( ) {

	use_bank ( nullptr );

}

const wchar_t* decompiler::bank_prototype_of ( const wchar_t* name, int32_t length ) {

	const type_bank* bank = current_bank;

	if ( !bank || length <= 0 )
		return nullptr;

	int32_t low = 0;
	int32_t high = bank->prototypes.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const bank_prototype& item = bank->prototypes [ static_cast < size_t > ( middle ) ];
		int32_t order = compare_wide ( bank_at ( *bank, item.name ), name, length );

		if ( !order )
			return bank_at ( *bank, item.text );

		if ( order < 0 )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

int32_t decompiler::bank_record ( const wchar_t* name, bool pointer, int32_t* alias ) {

	if ( alias )
		*alias = -1;

	const type_bank* bank = current_bank;

	if ( !bank || !name || !name [ 0 ] )
		return -1;

	char narrow [ 256 ];
	int32_t length = 0;
	bool tagged = false;

	if ( name [ 0 ] == L's' && name [ 1 ] == L't' && name [ 2 ] == L'r' && name [ 3 ] == L'u' && name [ 4 ] == L'c' && name [ 5 ] == L't' && name [ 6 ] == L' ' ) {

		name += 7;
		tagged = true;

	}

	for ( ; *name && length < 255; name++ ) {

		if ( *name == L' ' || *name == L'*' )
			break;

		narrow [ length++ ] = *name < 128 ? static_cast < char > ( *name ) : '?';

	}

	narrow [ length ] = 0;

	bool starred = false;

	for ( ; *name; name++ )
		starred = starred || *name == L'*';

	const typelib::store& db = bank->db;
	int32_t type = tagged ? db.find_tag ( narrow ) : db.find_type ( narrow );

	if ( type < 0 && !tagged )
		type = db.find_tag ( narrow );

	if ( type < 0 )
		return -1;

	if ( alias && starred && db.types [ static_cast < size_t > ( type ) ].kind == typelib::type_kind::TYPEDEF )
		*alias = type;

	int32_t stripped = db.strip ( type );

	if ( pointer && !starred ) {

		if ( stripped < 0 || db.types [ static_cast < size_t > ( stripped ) ].kind != typelib::type_kind::POINTER )
			return -1;

		stripped = db.strip ( db.types [ static_cast < size_t > ( stripped ) ].target );

	}

	return stripped >= 0 && db.is_record ( stripped ) ? stripped : -1;

}

bool decompiler::bank_pointer_alias ( const wchar_t* name, wchar_t* pointee, int32_t room ) {

	const type_bank* bank = current_bank;

	if ( !bank || !name )
		return false;

	for ( const wchar_t* at = name; *at; at++ ) {

		if ( *at == L' ' || *at == L'*' )
			return false;

	}

	int32_t record = bank_record ( name, true );

	if ( record < 0 || !bank->db.types [ static_cast < size_t > ( record ) ].name )
		return false;

	const char* text = bank->db.name_of ( bank->db.types [ static_cast < size_t > ( record ) ].name );
	int32_t k = 0;

	for ( ; text [ k ] && k < room - 1; k++ )
		pointee [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( text [ k ] ) );

	pointee [ k ] = 0;

	return !text [ k ];

}

int32_t decompiler::bank_shape_for ( const wchar_t* pointer_type ) {

	int32_t alias = -1;
	int32_t record = bank_record ( pointer_type, true, &alias );

	if ( record < 0 )
		return -1;

	if ( alias >= 0 && current_bank->alias_of_type [ static_cast < size_t > ( alias ) ] >= 0 )
		return current_bank->alias_of_type [ static_cast < size_t > ( alias ) ];

	return current_bank->shape_of_type [ static_cast < size_t > ( record ) ];

}

const decompiler::slot_struct* decompiler::bank_shape ( int32_t kind ) {

	const type_bank* bank = current_bank;

	if ( !bank || kind < 0 || kind >= bank->shapes.count ( ) )
		return nullptr;

	return &bank->shapes [ static_cast < size_t > ( kind ) ];

}

bool decompiler::member_inside ( const builtin_field& item, const builtin_field& outer ) {

	int32_t k = 0;

	while ( outer.name [ k ] && outer.name [ k ] == item.name [ k ] )
		k++;

	return !outer.name [ k ] && item.name [ k ] == L'.';

}

bool decompiler::member_siblings ( const builtin_field& a, const builtin_field& b ) {

	int32_t last_a = -1;
	int32_t last_b = -1;

	for ( int32_t i = 0; a.name [ i ]; i++ ) {

		if ( a.name [ i ] == L'.' )
			last_a = i;

	}

	for ( int32_t i = 0; b.name [ i ]; i++ ) {

		if ( b.name [ i ] == L'.' )
			last_b = i;

	}

	if ( last_a != last_b )
		return false;

	for ( int32_t i = 0; i < last_a; i++ ) {

		if ( a.name [ i ] != b.name [ i ] )
			return false;

	}

	return true;

}

const decompiler::builtin_field* decompiler::bank_member ( const wchar_t* owner, int64_t offset, int32_t& index, int32_t wanted ) {

	const type_bank* bank = current_bank;
	int32_t record = bank_record ( owner, false );

	if ( record < 0 )
		return nullptr;

	int32_t slot = bank->member_of_type [ static_cast < size_t > ( record ) ];

	if ( slot < 0 )
		return nullptr;

	const bank_range& range = bank->member_ranges [ static_cast < size_t > ( slot ) ];
	const builtin_field* best = nullptr;
	const builtin_field* path = nullptr;

	for ( int32_t i = 0; i < range.count; i++ ) {

		const builtin_field& item = bank->members [ static_cast < size_t > ( range.first + i ) ];

		if ( offset < item.offset || offset >= item.offset + static_cast < int64_t > ( item.size ) * item.count )
			continue;

		int64_t delta = offset - item.offset;
		bool whole = delta % item.size == 0;

		if ( !path ) {

			if ( !wanted && !whole )
				return nullptr;

			path = &item;
			best = whole ? &item : nullptr;
			index = static_cast < int32_t > ( delta / item.size );

			if ( !wanted )
				return best;

			continue;

		}

		bool open = !best || best->size != wanted || best->record;

		if ( member_inside ( item, *path ) && open ) {

			path = &item;

			if ( whole ) {

				best = &item;
				index = static_cast < int32_t > ( delta / item.size );

			}

			continue;

		}

		if ( whole && item.size == wanted && member_siblings ( item, *path ) && ( !best || best->size != wanted || ( best->record && !item.record ) ) ) {

			path = &item;
			best = &item;
			index = static_cast < int32_t > ( delta / item.size );

		}

	}

	return best;

}