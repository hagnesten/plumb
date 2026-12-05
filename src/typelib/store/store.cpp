#include "typelib/store/store.h"

const char* const typelib::basic_names [ static_cast < int32_t > ( basic::COUNT ) ] = {
	"void", "_Bool", "char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned int",
	"long", "unsigned long", "long long", "unsigned long long", "__int128", "unsigned __int128",
	"_Float16", "float", "double", "long double", "__float128", "_Complex float", "_Complex double", "_Complex long double",
	"__builtin_va_list"
};

const char* const typelib::convention_names [ static_cast < int32_t > ( convention::COUNT ) ] = {
	"", "__cdecl", "__stdcall", "__fastcall", "__thiscall", "__vectorcall", "__pascal", "__regcall", "__ms_abi", "__sysv_abi"
};

int32_t typelib::basic_size ( const target_info& info, basic kind, int32_t& align ) {

	int32_t size = 1;

	switch ( kind ) {

		case basic::NOTHING:
		case basic::BOOLEAN:
		case basic::PLAIN_CHAR:
		case basic::SIGNED_CHAR:
		case basic::UNSIGNED_CHAR:
			size = 1;
			break;

		case basic::SHORT_INT:
		case basic::UNSIGNED_SHORT:
		case basic::HALF_FLOAT:
			size = 2;
			break;

		case basic::PLAIN_INT:
		case basic::UNSIGNED_INT:
		case basic::SINGLE_FLOAT:
			size = 4;
			break;

		case basic::LONG_INT:
		case basic::UNSIGNED_LONG:
			size = info.long_size;
			break;

		case basic::LONG_LONG:
		case basic::UNSIGNED_LONG_LONG:
		case basic::DOUBLE_FLOAT:
			size = 8;
			break;

		case basic::INT128:
		case basic::UNSIGNED_INT128:
		case basic::QUAD_FLOAT:
			size = 16;
			break;

		case basic::LONG_DOUBLE:
			align = info.long_double_align;
			return info.long_double_size;

		case basic::COMPLEX_FLOAT:
			align = 4;
			return 8;

		case basic::COMPLEX_DOUBLE:
			align = 8;
			return 16;

		case basic::COMPLEX_LONG_DOUBLE:
			align = info.long_double_align;
			return info.long_double_size * 2;

		case basic::VA_LIST:
			align = info.va_list_align;
			return info.va_list_size;

		default:
			break;

	}

	align = size;

	return size;

}

bool typelib::basic_unsigned ( const target_info& info, basic kind ) {

	switch ( kind ) {

		case basic::BOOLEAN:
		case basic::UNSIGNED_CHAR:
		case basic::UNSIGNED_SHORT:
		case basic::UNSIGNED_INT:
		case basic::UNSIGNED_LONG:
		case basic::UNSIGNED_LONG_LONG:
		case basic::UNSIGNED_INT128:
			return true;

		case basic::PLAIN_CHAR:
			return !info.char_signed;

		default:
			return false;

	}

}

bool typelib::basic_integer ( basic kind ) {

	return kind >= basic::BOOLEAN && kind <= basic::UNSIGNED_INT128;

}

bool typelib::basic_floating ( basic kind ) {

	return kind >= basic::HALF_FLOAT && kind <= basic::COMPLEX_LONG_DOUBLE;

}

typelib::store::store ( ) {

	seed ( );

}

void typelib::store::set_target ( target_kind kind ) {

	info = target_details ( kind );
	clear ( );

}

void typelib::store::clear ( ) {

	names.reset ( );
	types.clear ( );
	fields.clear ( );
	params.clear ( );
	constants.clear ( );
	functions.clear ( );
	tag_of.clear ( );
	typedef_of.clear ( );
	function_of.clear ( );
	constant_of.clear ( );
	seed ( );

}

void typelib::store::seed ( ) {

	slots.fill ( 256, -1 );
	used_slots = 0;

	for ( int32_t i = 0; i < static_cast < int32_t > ( basic::COUNT ); i++ ) {

		type_entry& entry = types.emplace ( );

		entry.kind = type_kind::BUILTIN;
		entry.primitive = static_cast < basic > ( i );
		entry.flags = TYPE_COMPLETE;
		entry.size = basic_size ( info, entry.primitive, entry.align );
		basic_ids [ i ] = types.count ( ) - 1;

	}

	int32_t wide = info.wchar_size == 2 ? builtin ( basic::UNSIGNED_SHORT ) : builtin ( info.wchar_signed ? basic::PLAIN_INT : basic::UNSIGNED_INT );

	set_typedef ( names.intern ( "wchar_t" ), new_typedef ( names.intern ( "wchar_t" ), wide ) );
	set_typedef ( names.intern ( "char16_t" ), new_typedef ( names.intern ( "char16_t" ), builtin ( basic::UNSIGNED_SHORT ) ) );
	set_typedef ( names.intern ( "char32_t" ), new_typedef ( names.intern ( "char32_t" ), builtin ( basic::UNSIGNED_INT ) ) );
	set_typedef ( names.intern ( "__builtin_va_list" ), new_typedef ( names.intern ( "__builtin_va_list" ), builtin ( basic::VA_LIST ) ) );
	set_typedef ( names.intern ( "__int128_t" ), new_typedef ( names.intern ( "__int128_t" ), builtin ( basic::INT128 ) ) );
	set_typedef ( names.intern ( "__uint128_t" ), new_typedef ( names.intern ( "__uint128_t" ), builtin ( basic::UNSIGNED_INT128 ) ) );

	if ( info.kind == target_kind::LINUX_ARM64 || info.kind == target_kind::ANDROID_ARM64 || info.kind == target_kind::MACOS_ARM64 ) {

		const char* singles [ 2 ] = { "__Float32x4_t", "__SVFloat32_t" };
		const char* doubles [ 2 ] = { "__Float64x2_t", "__SVFloat64_t" };

		for ( const char* name : singles )
			set_typedef ( names.intern ( name ), new_typedef ( names.intern ( name ), array_of ( builtin ( basic::SINGLE_FLOAT ), 4 ) ) );

		for ( const char* name : doubles )
			set_typedef ( names.intern ( name ), new_typedef ( names.intern ( name ), array_of ( builtin ( basic::DOUBLE_FLOAT ), 2 ) ) );

		set_typedef ( names.intern ( "__SVBool_t" ), new_typedef ( names.intern ( "__SVBool_t" ), array_of ( builtin ( basic::UNSIGNED_CHAR ), 2 ) ) );

	}

}

int32_t typelib::store::builtin ( basic kind ) {

	return basic_ids [ static_cast < int32_t > ( kind ) ];

}

uint32_t typelib::store::derived_hash ( type_kind kind, int32_t target, int64_t length, uint8_t quals ) const {

	uint64_t mixed = static_cast < uint64_t > ( kind ) * 0x9E3779B97F4A7C15ull;

	mixed ^= static_cast < uint64_t > ( static_cast < uint32_t > ( target ) ) * 0xC2B2AE3D27D4EB4Full;
	mixed ^= static_cast < uint64_t > ( length ) * 0x165667B19E3779F9ull;
	mixed ^= static_cast < uint64_t > ( quals ) << 56;
	mixed ^= mixed >> 29;

	return static_cast < uint32_t > ( mixed ^ ( mixed >> 32 ) );

}

int32_t typelib::store::find_derived ( type_kind kind, int32_t target, int64_t length, uint8_t quals ) const {

	uint32_t mask = static_cast < uint32_t > ( slots.count ( ) - 1 );
	uint32_t slot = derived_hash ( kind, target, length, quals ) & mask;

	while ( true ) {

		int32_t id = slots [ slot ];

		if ( id < 0 )
			return -1;

		const type_entry& entry = types [ static_cast < size_t > ( id ) ];

		if ( entry.kind == kind && entry.target == target && entry.length == length && entry.quals == quals )
			return id;

		slot = ( slot + 1 ) & mask;

	}

}

void typelib::store::grow_slots ( ) {

	int32_t room = slots.count ( ) * 2;

	slots.fill ( static_cast < size_t > ( room ), -1 );
	used_slots = 0;

	for ( int32_t id = 0; id < types.count ( ); id++ ) {

		const type_entry& entry = types [ static_cast < size_t > ( id ) ];

		if ( entry.kind == type_kind::POINTER || entry.kind == type_kind::ARRAY || entry.kind == type_kind::QUALIFIED )
			add_derived ( id );

	}

}

void typelib::store::add_derived ( int32_t type ) {

	if ( ( used_slots + 1 ) * 2 > slots.count ( ) ) {

		grow_slots ( );

		if ( find_derived ( types [ static_cast < size_t > ( type ) ].kind, types [ static_cast < size_t > ( type ) ].target, types [ static_cast < size_t > ( type ) ].length, types [ static_cast < size_t > ( type ) ].quals ) == type )
			return;

	}

	const type_entry& entry = types [ static_cast < size_t > ( type ) ];
	uint32_t mask = static_cast < uint32_t > ( slots.count ( ) - 1 );
	uint32_t slot = derived_hash ( entry.kind, entry.target, entry.length, entry.quals ) & mask;

	while ( slots [ slot ] >= 0 )
		slot = ( slot + 1 ) & mask;

	slots [ slot ] = type;
	used_slots++;

}

int32_t typelib::store::pointer_to ( int32_t target ) {

	int32_t found = find_derived ( type_kind::POINTER, target, 0, 0 );

	if ( found >= 0 )
		return found;

	type_entry& entry = types.emplace ( );

	entry.kind = type_kind::POINTER;
	entry.target = target;
	entry.flags = TYPE_COMPLETE;
	entry.size = info.pointer_size;
	entry.align = info.pointer_size;
	add_derived ( types.count ( ) - 1 );

	return types.count ( ) - 1;

}

int32_t typelib::store::array_of ( int32_t element, int64_t length ) {

	int32_t found = find_derived ( type_kind::ARRAY, element, length, 0 );

	if ( found >= 0 )
		return found;

	type_entry& entry = types.emplace ( );

	entry.kind = type_kind::ARRAY;
	entry.target = element;
	entry.length = length;
	add_derived ( types.count ( ) - 1 );

	return types.count ( ) - 1;

}

int32_t typelib::store::qualified ( int32_t target, uint8_t quals ) {

	if ( !quals || target < 0 )
		return target;

	if ( types [ static_cast < size_t > ( target ) ].kind == type_kind::QUALIFIED ) {

		quals |= types [ static_cast < size_t > ( target ) ].quals;
		target = types [ static_cast < size_t > ( target ) ].target;

	}

	int32_t found = find_derived ( type_kind::QUALIFIED, target, 0, quals );

	if ( found >= 0 )
		return found;

	type_entry& entry = types.emplace ( );

	entry.kind = type_kind::QUALIFIED;
	entry.target = target;
	entry.quals = quals;
	add_derived ( types.count ( ) - 1 );

	return types.count ( ) - 1;

}

int32_t typelib::store::function_type ( int32_t result, const base::list < param_entry >& list, uint16_t flags, convention call ) {

	type_entry entry;

	entry.kind = type_kind::FUNCTION;
	entry.target = result;
	entry.first = params.count ( );
	entry.count = list.count ( );
	entry.flags = static_cast < uint16_t > ( flags | TYPE_COMPLETE );
	entry.call = call;
	entry.size = 1;

	for ( const param_entry& item : list )
		params.push ( item );

	types.push ( entry );

	return types.count ( ) - 1;

}

int32_t typelib::store::new_record ( type_kind kind, uint32_t name ) {

	type_entry& entry = types.emplace ( );

	entry.kind = kind;
	entry.name = name;
	entry.first = fields.count ( );

	return types.count ( ) - 1;

}

int32_t typelib::store::new_enum ( uint32_t name ) {

	type_entry& entry = types.emplace ( );

	entry.kind = type_kind::ENUMERATED;
	entry.name = name;
	entry.target = builtin ( basic::PLAIN_INT );
	entry.size = 4;
	entry.align = 4;
	entry.first = constants.count ( );

	return types.count ( ) - 1;

}

int32_t typelib::store::new_typedef ( uint32_t name, int32_t target ) {

	type_entry& entry = types.emplace ( );

	entry.kind = type_kind::TYPEDEF;
	entry.name = name;
	entry.target = target;
	entry.flags = TYPE_COMPLETE;

	return types.count ( ) - 1;

}

void typelib::store::put ( base::list < int32_t >& map, uint32_t name, int32_t value ) {

	while ( map.count ( ) <= static_cast < int32_t > ( name ) )
		map.push ( -1 );

	map [ name ] = value;

}

int32_t typelib::store::get ( const base::list < int32_t >& map, uint32_t name ) {

	return static_cast < int32_t > ( name ) < map.count ( ) ? map [ name ] : -1;

}

int32_t typelib::store::tag ( uint32_t name ) const {

	return get ( tag_of, name );

}

int32_t typelib::store::typedef_named ( uint32_t name ) const {

	return get ( typedef_of, name );

}

int32_t typelib::store::function_named ( uint32_t name ) const {

	return get ( function_of, name );

}

int32_t typelib::store::constant_named ( uint32_t name ) const {

	return get ( constant_of, name );

}

void typelib::store::set_tag ( uint32_t name, int32_t type ) {

	put ( tag_of, name, type );

}

void typelib::store::set_typedef ( uint32_t name, int32_t type ) {

	put ( typedef_of, name, type );

}

void typelib::store::set_function ( uint32_t name, int32_t index ) {

	put ( function_of, name, index );

}

void typelib::store::set_constant ( uint32_t name, int32_t index ) {

	put ( constant_of, name, index );

}

int32_t typelib::store::find_tag ( const char* text ) const {

	int32_t id = names.find ( text );

	return id < 0 ? -1 : tag ( static_cast < uint32_t > ( id ) );

}

int32_t typelib::store::find_typedef ( const char* text ) const {

	int32_t id = names.find ( text );

	return id < 0 ? -1 : typedef_named ( static_cast < uint32_t > ( id ) );

}

int32_t typelib::store::find_function ( const char* text ) const {

	int32_t id = names.find ( text );

	return id < 0 ? -1 : function_named ( static_cast < uint32_t > ( id ) );

}

int32_t typelib::store::find_constant ( const char* text ) const {

	int32_t id = names.find ( text );

	return id < 0 ? -1 : constant_named ( static_cast < uint32_t > ( id ) );

}

int32_t typelib::store::find_type ( const char* text ) const {

	int32_t found = find_typedef ( text );

	return found >= 0 ? found : find_tag ( text );

}

int32_t typelib::store::strip ( int32_t type ) const {

	for ( int32_t guard = 0; type >= 0 && guard < 256; guard++ ) {

		const type_entry& entry = types [ static_cast < size_t > ( type ) ];

		if ( entry.kind != type_kind::TYPEDEF && entry.kind != type_kind::QUALIFIED )
			return type;

		type = entry.target;

	}

	return type;

}

uint8_t typelib::store::qualifiers_of ( int32_t type ) const {

	uint8_t quals = 0;

	for ( int32_t guard = 0; type >= 0 && guard < 256; guard++ ) {

		const type_entry& entry = types [ static_cast < size_t > ( type ) ];

		if ( entry.kind == type_kind::QUALIFIED )
			quals |= entry.quals;
		else if ( entry.kind != type_kind::TYPEDEF )
			break;

		type = entry.target;

	}

	return quals;

}

int64_t typelib::store::size_of ( int32_t type ) const {

	for ( int32_t guard = 0; type >= 0 && guard < 256; guard++ ) {

		const type_entry& entry = types [ static_cast < size_t > ( type ) ];

		switch ( entry.kind ) {

			case type_kind::TYPEDEF:
				type = entry.target;
				break;

			case type_kind::QUALIFIED:

				if ( ( entry.quals & QUAL_PTR32 ) && is_pointer ( entry.target ) )
					return 4;

				type = entry.target;
				break;

			case type_kind::ARRAY: {

				if ( entry.length <= 0 )
					return 0;

				int64_t element = size_of ( entry.target );

				return element * entry.length;

			}

			default:
				return entry.size;

		}

	}

	return 0;

}

int32_t typelib::store::align_of ( int32_t type ) const {

	int32_t raised = 0;

	for ( int32_t guard = 0; type >= 0 && guard < 256; guard++ ) {

		const type_entry& entry = types [ static_cast < size_t > ( type ) ];

		switch ( entry.kind ) {

			case type_kind::TYPEDEF:

				if ( entry.required > raised )
					raised = entry.required;

				type = entry.target;
				break;

			case type_kind::QUALIFIED:

				if ( ( entry.quals & QUAL_PTR32 ) && is_pointer ( entry.target ) )
					return raised > 4 ? raised : 4;

				type = entry.target;
				break;

			case type_kind::ARRAY:
				type = entry.target;
				break;

			case type_kind::FUNCTION:
				return 1;

			default: {

				int32_t align = entry.align > 0 ? entry.align : 1;

				return raised > align ? raised : align;

			}

		}

	}

	return 1;

}

int32_t typelib::store::required_of ( int32_t type ) const {

	int32_t raised = 0;

	for ( int32_t guard = 0; type >= 0 && guard < 256; guard++ ) {

		const type_entry& entry = types [ static_cast < size_t > ( type ) ];

		if ( entry.required > raised )
			raised = entry.required;

		if ( entry.kind == type_kind::TYPEDEF || entry.kind == type_kind::QUALIFIED || entry.kind == type_kind::ARRAY ) {

			type = entry.target;

			continue;

		}

		break;

	}

	return raised;

}

bool typelib::store::complete ( int32_t type ) const {

	int32_t base = strip ( type );

	if ( base < 0 )
		return false;

	const type_entry& entry = types [ static_cast < size_t > ( base ) ];

	if ( entry.kind == type_kind::ARRAY )
		return entry.length >= 0 && complete ( entry.target );

	if ( entry.kind == type_kind::BUILTIN )
		return entry.primitive != basic::NOTHING;

	return ( entry.flags & TYPE_COMPLETE ) != 0;

}

bool typelib::store::is_record ( int32_t type ) const {

	int32_t base = strip ( type );

	return base >= 0 && ( types [ static_cast < size_t > ( base ) ].kind == type_kind::STRUCTURE || types [ static_cast < size_t > ( base ) ].kind == type_kind::UNIFIED );

}

bool typelib::store::is_integer ( int32_t type ) const {

	int32_t base = strip ( type );

	if ( base < 0 )
		return false;

	const type_entry& entry = types [ static_cast < size_t > ( base ) ];

	return entry.kind == type_kind::ENUMERATED || ( entry.kind == type_kind::BUILTIN && basic_integer ( entry.primitive ) );

}

bool typelib::store::is_unsigned ( int32_t type ) const {

	int32_t base = strip ( type );

	if ( base < 0 )
		return false;

	const type_entry& entry = types [ static_cast < size_t > ( base ) ];

	if ( entry.kind == type_kind::ENUMERATED )
		return is_unsigned ( entry.target );

	if ( entry.kind == type_kind::POINTER )
		return true;

	return entry.kind == type_kind::BUILTIN && basic_unsigned ( info, entry.primitive );

}

bool typelib::store::is_pointer ( int32_t type ) const {

	int32_t base = strip ( type );

	return base >= 0 && types [ static_cast < size_t > ( base ) ].kind == type_kind::POINTER;

}

int32_t typelib::store::member ( int32_t record, uint32_t name, int64_t& offset, int32_t depth ) const {

	int32_t base = strip ( record );

	if ( base < 0 || depth > 32 || !is_record ( base ) )
		return -1;

	const type_entry& entry = types [ static_cast < size_t > ( base ) ];

	for ( int32_t i = 0; i < entry.count; i++ ) {

		int32_t index = entry.first + i;
		const field_entry& item = fields [ static_cast < size_t > ( index ) ];

		if ( item.name == name && name ) {

			offset = item.offset;

			return index;

		}

		if ( !item.name && is_record ( item.type ) ) {

			int64_t inner = 0;
			int32_t found = member ( item.type, name, inner, depth + 1 );

			if ( found >= 0 ) {

				offset = item.offset + inner;

				return found;

			}

		}

	}

	return -1;

}

bool typelib::store::member_path ( int32_t type, const char* path, int64_t& offset, int32_t& field ) const {

	offset = 0;
	field = -1;

	int32_t current = type;
	int32_t at = 0;

	while ( path [ at ] ) {

		int32_t begin = at;

		while ( path [ at ] && path [ at ] != '.' && path [ at ] != '[' )
			at++;

		int32_t found = names.find ( path + begin, at - begin );

		if ( found < 0 )
			return false;

		int64_t inner = 0;

		field = member ( current, static_cast < uint32_t > ( found ), inner );

		if ( field < 0 )
			return false;

		offset += inner;
		current = fields [ static_cast < size_t > ( field ) ].type;

		while ( path [ at ] == '[' ) {

			at++;

			int64_t index = 0;

			while ( path [ at ] >= '0' && path [ at ] <= '9' )
				index = index * 10 + ( path [ at++ ] - '0' );

			if ( path [ at ] == ']' )
				at++;

			int32_t array = strip ( current );

			if ( array < 0 || types [ static_cast < size_t > ( array ) ].kind != type_kind::ARRAY )
				return false;

			current = types [ static_cast < size_t > ( array ) ].target;
			offset += index * size_of ( current );

		}

		if ( path [ at ] == '.' )
			at++;

	}

	return field >= 0;

}

const char* typelib::store::name_of ( uint32_t name ) const {

	return names.text ( name );

}

typelib::store_counts typelib::store::counts ( ) const {

	store_counts out;

	for ( const type_entry& entry : types ) {

		if ( entry.kind == type_kind::STRUCTURE && ( entry.flags & TYPE_COMPLETE ) )
			out.structs++;
		else if ( entry.kind == type_kind::UNIFIED && ( entry.flags & TYPE_COMPLETE ) )
			out.unions++;
		else if ( entry.kind == type_kind::ENUMERATED && ( entry.flags & TYPE_COMPLETE ) )
			out.enums++;
		else if ( entry.kind == type_kind::TYPEDEF )
			out.typedefs++;

	}

	out.functions = functions.count ( );
	out.constants = constants.count ( );
	out.fields = fields.count ( );
	out.types = types.count ( );

	return out;

}

void typelib::store::rebuild_names ( ) {

	tag_of.clear ( );
	typedef_of.clear ( );
	function_of.clear ( );
	constant_of.clear ( );
	slots.fill ( 256, -1 );
	used_slots = 0;

	for ( int32_t i = 0; i < types.count ( ); i++ ) {

		const type_entry& entry = types [ static_cast < size_t > ( i ) ];

		if ( entry.kind == type_kind::BUILTIN && static_cast < int32_t > ( entry.primitive ) < static_cast < int32_t > ( basic::COUNT ) && i < static_cast < int32_t > ( basic::COUNT ) )
			basic_ids [ static_cast < int32_t > ( entry.primitive ) ] = i;

		if ( entry.kind == type_kind::POINTER || entry.kind == type_kind::ARRAY || entry.kind == type_kind::QUALIFIED )
			add_derived ( i );

		if ( entry.kind == type_kind::TYPEDEF && entry.name )
			set_typedef ( entry.name, i );

		if ( ( entry.kind == type_kind::STRUCTURE || entry.kind == type_kind::UNIFIED || entry.kind == type_kind::ENUMERATED ) && entry.name ) {

			int32_t previous = tag ( entry.name );

			if ( previous < 0 || ( entry.flags & TYPE_COMPLETE ) )
				set_tag ( entry.name, i );

		}

	}

	for ( int32_t i = 0; i < functions.count ( ); i++ )
		set_function ( functions [ static_cast < size_t > ( i ) ].name, i );

	for ( int32_t i = 0; i < constants.count ( ); i++ )
		set_constant ( constants [ static_cast < size_t > ( i ) ].name, i );

}