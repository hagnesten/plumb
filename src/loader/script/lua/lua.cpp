#include "loader/script/lua/lua.h"
#include "bytecode/lua/lua.h"

uint8_t loader::lua_reader::u8 ( ) {

	if ( at >= size ) {

		broken = true;

		return 0;

	}

	return data [ at++ ];

}

uint64_t loader::lua_reader::fixed ( uint32_t width ) {

	uint64_t value = 0;

	for ( uint32_t i = 0; i < width; i++ ) {

		uint64_t byte = u8 ( );

		value |= big ? byte << ( ( width - 1 - i ) * 8 ) : byte << ( i * 8 );

	}

	return value;

}

uint64_t loader::lua_reader::varint ( ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < 10; i++ ) {

		uint8_t byte = u8 ( );

		value = ( value << 7 ) | ( byte & 0x7F );

		if ( byte & 0x80 )
			return value;

	}

	broken = true;

	return value;

}

uint64_t loader::lua_reader::uleb ( ) {

	uint64_t value = 0;

	for ( int32_t shift = 0; shift < 64; shift += 7 ) {

		uint8_t byte = u8 ( );

		value |= static_cast < uint64_t > ( byte & 0x7F ) << shift;

		if ( !( byte & 0x80 ) )
			return value;

	}

	broken = true;

	return value;

}

bool loader::lua_reader::string ( base::text& out, bool& present ) {

	uint64_t length = 0;

	present = false;
	out.set ( L"" );

	if ( version == 0x51 || version == 0x52 )
		length = fixed ( size_size );
	else if ( version == 0x53 ) {

		length = u8 ( );

		if ( length == 0xFF )
			length = fixed ( size_size );

	} else
		length = varint ( );

	if ( !length )
		return !broken;

	length--;

	if ( at + length > size ) {

		broken = true;

		return false;

	}

	wchar_t text [ 256 ];
	uint64_t shown = length > 255 ? 255 : length;

	for ( uint64_t i = 0; i < shown; i++ )
		text [ i ] = static_cast < wchar_t > ( data [ at + i ] );

	text [ shown ] = 0;
	out.set ( text );
	at += length;
	present = true;

	if ( version == 0x51 || version == 0x52 )
		u8 ( );

	return !broken;

}

void loader::lua_reader::number ( base::writer& out, bool integer ) {

	if ( integer ) {

		out.number ( static_cast < int64_t > ( fixed ( integer_size ) ) );

		return;

	}

	uint64_t bits = fixed ( number_size );
	double value = 0;

	if ( number_size == 8 )
		__builtin_memcpy ( &value, &bits, 8 );
	else {

		uint32_t narrow = static_cast < uint32_t > ( bits );
		float single = 0;

		__builtin_memcpy ( &single, &narrow, 4 );
		value = single;

	}

	if ( value == static_cast < double > ( static_cast < int64_t > ( value ) ) && value < 1e15 && value > -1e15 )
		out.number ( static_cast < int64_t > ( value ) ).add ( L".0" );
	else
		out.fixed ( value, 6 );

}

bool loader::lua_reader::function ( int32_t parent, const base::text& inherited ) {

	if ( ++depth > 64 || broken )
		return false;

	int32_t self = image->functions.count ( );

	image->functions.emplace ( ).parent = parent;

	base::text source = inherited;
	bool present = false;
	uint32_t line = 0;
	bool v54 = version == 0x54;

	if ( version == 0x53 || v54 ) {

		base::text own;

		string ( own, present );

		if ( present )
			source = own;

	}

	if ( version == 0x51 ) {

		base::text own;

		string ( own, present );

		if ( present )
			source = own;

	}

	line = static_cast < uint32_t > ( v54 ? varint ( ) : fixed ( int_size ) );
	v54 ? varint ( ) : fixed ( int_size );

	if ( version == 0x51 )
		u8 ( );

	u8 ( );
	u8 ( );
	u8 ( );

	uint64_t code_count = v54 ? varint ( ) : fixed ( int_size );

	if ( broken || code_count > ( size - at ) / 4 )
		return false;

	image->functions [ static_cast < size_t > ( self ) ].address = at;
	image->functions [ static_cast < size_t > ( self ) ].size = code_count * 4;
	image->functions [ static_cast < size_t > ( self ) ].line = line;
	at += code_count * 4;

	base::list < base::text > constants;
	uint64_t constant_count = v54 ? varint ( ) : fixed ( int_size );

	for ( uint64_t i = 0; i < constant_count && !broken; i++ ) {

		uint8_t type = u8 ( );
		base::writer text;

		if ( type == 0 )
			text.add ( L"nil" );
		else if ( type == 1 && !v54 )
			text.add ( u8 ( ) ? L"true" : L"false" );
		else if ( type == 1 && v54 )
			text.add ( L"false" );
		else if ( type == 0x11 && v54 )
			text.add ( L"true" );
		else if ( type == 3 && ( version == 0x51 || version == 0x52 ) )
			number ( text, false );
		else if ( type == 3 && version == 0x53 )
			number ( text, false );
		else if ( type == 0x13 && version == 0x53 )
			number ( text, true );
		else if ( type == 3 && v54 )
			number ( text, true );
		else if ( type == 0x13 && v54 )
			number ( text, false );
		else if ( type == 4 || type == 0x14 ) {

			base::text value;

			string ( value, present );
			text.add ( L"\"" ).add ( value.get ( ) ).add ( L"\"" );

		} else {

			broken = true;

			break;

		}

		constants.push ( base::text ( text.text ( ) ) );

	}

	uint64_t upvalue_count = 0;

	if ( version == 0x53 || v54 ) {

		upvalue_count = v54 ? varint ( ) : fixed ( int_size );
		at += upvalue_count * ( v54 ? 3 : 2 );

	}

	base::list < int32_t > children;
	uint64_t protos = v54 ? varint ( ) : fixed ( int_size );

	for ( uint64_t i = 0; i < protos && !broken; i++ ) {

		children.push ( image->functions.count ( ) );

		if ( !function ( self, source ) )
			return false;

	}

	if ( version == 0x52 ) {

		upvalue_count = fixed ( int_size );
		at += upvalue_count * 2;

		base::text own;

		string ( own, present );

	}

	uint64_t lines = v54 ? varint ( ) : fixed ( int_size );

	at += v54 ? lines : lines * int_size;

	if ( v54 ) {

		uint64_t absolute = varint ( );

		for ( uint64_t i = 0; i < absolute && !broken; i++ ) {

			varint ( );
			varint ( );

		}

	}

	base::list < base::text > locals;
	uint64_t local_count = v54 ? varint ( ) : fixed ( int_size );

	for ( uint64_t i = 0; i < local_count && !broken; i++ ) {

		base::text name;

		string ( name, present );
		locals.push ( name );
		v54 ? varint ( ) : fixed ( int_size );
		v54 ? varint ( ) : fixed ( int_size );

	}

	base::list < base::text > upvalues;
	uint64_t names = v54 ? varint ( ) : fixed ( int_size );

	for ( uint64_t i = 0; i < names && !broken; i++ ) {

		base::text name;

		string ( name, present );
		upvalues.push ( name );

	}

	if ( broken || at > size )
		return false;

	script_function& made = image->functions [ static_cast < size_t > ( self ) ];
	base::writer title;

	if ( parent < 0 )
		title.add ( L"main" );
	else
		title.add ( L"f" ).number ( self ).add ( L"_line" ).number ( line );

	made.name.set ( title.text ( ) );
	made.constants = base::move ( constants );
	made.locals = base::move ( locals );
	made.names = base::move ( upvalues );
	made.children = base::move ( children );
	depth--;

	return true;

}

bool loader::lua_reader::jit_function ( base::list < int32_t >& stack ) {

	uint64_t length = uleb ( );

	if ( !length || broken )
		return false;

	uint64_t start = at;
	uint64_t end = start + length;

	if ( end > size ) {

		broken = true;

		return false;

	}

	int32_t self = image->functions.count ( );
	script_function& made = image->functions.emplace ( );
	bool stripped = ( image->magic & 2 ) != 0;

	u8 ( );
	u8 ( );
	u8 ( );

	uint32_t upvalues = u8 ( );
	uint64_t gc_count = uleb ( );
	uint64_t number_count = uleb ( );
	uint64_t code_count = uleb ( );
	uint32_t line = 0;

	if ( !stripped ) {

		uint64_t debug = uleb ( );

		if ( debug ) {

			line = static_cast < uint32_t > ( uleb ( ) );
			uleb ( );

		}

	}

	made.address = at;
	made.size = code_count * 4;
	made.line = line;
	at += code_count * 4 + upvalues * 2ull;

	base::list < base::text > constants;

	for ( uint64_t i = 0; i < gc_count && !broken; i++ ) {

		uint64_t type = uleb ( );
		base::writer text;
		int32_t child = -1;

		if ( type == 0 ) {

			if ( !stack.empty ( ) ) {

				child = stack.back ( );
				image->functions [ static_cast < size_t > ( child ) ].parent = self;
				stack.pop ( );

			}

			text.add ( L"<function>" );

		} else if ( type == 1 ) {

			uint64_t array = uleb ( );
			uint64_t hash = uleb ( );

			for ( uint64_t k = 0; k < array + hash * 2 && !broken; k++ ) {

				uint64_t item = uleb ( );

				if ( item == 3 )
					uleb ( );
				else if ( item == 4 ) {

					uleb ( );
					uleb ( );

				} else if ( item >= 5 )
					at += item - 5;

			}

			text.add ( L"<table>" );

		} else if ( type == 2 || type == 3 ) {

			uleb ( );
			uleb ( );
			text.add ( L"<cdata>" );

		} else if ( type == 4 ) {

			for ( int32_t k = 0; k < 4; k++ )
				uleb ( );

			text.add ( L"<complex>" );

		} else {

			uint64_t count = type - 5;
			wchar_t value [ 256 ];
			uint64_t shown = count > 255 ? 255 : count;

			for ( uint64_t k = 0; k < shown && at + k < size; k++ )
				value [ k ] = static_cast < wchar_t > ( data [ at + k ] );

			value [ shown ] = 0;
			at += count;
			text.add ( L"\"" ).add ( value ).add ( L"\"" );

		}

		constants.push ( base::text ( text.text ( ) ) );
		made.children.push ( child );

	}

	for ( uint64_t i = 0; i < number_count && !broken; i++ ) {

		uint8_t first = at < size ? data [ at ] : 0;
		uint64_t low = ( uleb ( ) >> 1 ) & 0xFFFFFFFFull;
		base::writer text;

		if ( first & 1 ) {

			uint64_t bits = low | ( ( uleb ( ) & 0xFFFFFFFFull ) << 32 );
			double value = 0;

			__builtin_memcpy ( &value, &bits, 8 );

			if ( value == static_cast < double > ( static_cast < int64_t > ( value ) ) && value < 1e15 && value > -1e15 )
				text.number ( static_cast < int64_t > ( value ) ).add ( L".0" );
			else
				text.fixed ( value, 6 );

		} else
			text.number ( static_cast < int64_t > ( static_cast < int32_t > ( low ) ) );
		made.cells.push ( base::text ( text.text ( ) ) );

	}

	image->functions [ static_cast < size_t > ( self ) ].constants = base::move ( constants );
	at = end;
	stack.push ( self );

	return !broken;

}

bool loader::lua_read ( const uint8_t* data, uint64_t size, script_image& out ) {

	out = script_image ( );

	if ( size < 12 || data [ 0 ] != 0x1B || data [ 1 ] != 'L' )
		return false;

	lua_reader reader;

	reader.data = data;
	reader.size = size;
	reader.image = &out;

	if ( data [ 2 ] == 'J' ) {

		reader.at = 4;
		out.kind = script_kind::luajit;
		out.minor = data [ 3 ];
		out.magic = static_cast < uint32_t > ( reader.uleb ( ) );
		reader.big = ( out.magic & 1 ) != 0;

		if ( !( out.magic & 2 ) )
			reader.at += reader.uleb ( );

		base::list < int32_t > stack;

		while ( reader.at < size && reader.jit_function ( stack ) ) {

		}

		if ( out.functions.empty ( ) )
			return false;

		for ( int32_t i = 0; i < out.functions.count ( ); i++ ) {

			script_function& item = out.functions [ static_cast < size_t > ( i ) ];
			base::writer title;

			if ( i == out.functions.count ( ) - 1 )
				title.add ( L"main" );
			else
				title.add ( L"f" ).number ( i ).add ( L"_line" ).number ( item.line );

			item.name.set ( title.text ( ) );

		}

		out.functions.back ( ).parent = -1;
		out.big = reader.big;
		bytecode::lua_name_functions ( out, data, size );

		return true;

	}

	if ( data [ 2 ] != 'u' || data [ 3 ] != 'a' )
		return false;

	reader.version = data [ 4 ];
	reader.at = 6;

	if ( reader.version == 0x51 || reader.version == 0x52 ) {

		reader.big = data [ 6 ] == 0;
		reader.int_size = data [ 7 ];
		reader.size_size = data [ 8 ];
		reader.number_size = data [ 10 ];
		reader.at = reader.version == 0x51 ? 12 : 18;

	} else if ( reader.version == 0x53 ) {

		reader.int_size = data [ 12 ];
		reader.size_size = data [ 13 ];
		reader.integer_size = data [ 15 ];
		reader.number_size = data [ 16 ];
		reader.big = data [ 17 ] == 0 && data [ 17 + reader.integer_size - 1 ] == 0x78;
		reader.at = 17 + reader.integer_size + reader.number_size + 1;

	} else if ( reader.version == 0x54 ) {

		reader.integer_size = data [ 13 ];
		reader.number_size = data [ 14 ];
		reader.big = data [ 15 ] == 0 && data [ 15 + reader.integer_size - 1 ] == 0x78;
		reader.at = 15 + reader.integer_size + reader.number_size + 1;

	} else
		return false;

	if ( reader.int_size > 8 || reader.size_size > 8 || reader.number_size > 8 || reader.integer_size > 8 )
		return false;

	out.kind = reader.version == 0x51 ? script_kind::lua51 : ( reader.version == 0x52 ? script_kind::lua52 : ( reader.version == 0x53 ? script_kind::lua53 : script_kind::lua54 ) );
	out.minor = reader.version & 0x0F;
	out.big = reader.big;

	base::text source;

	if ( !reader.function ( -1, source ) || out.functions.empty ( ) )
		return false;

	bytecode::lua_name_functions ( out, data, size );

	return true;

}

bool loader::lua_parse ( binary& file ) {

	if ( file.size < 12 || file.data [ 0 ] != 0x1B || file.data [ 1 ] != 'L' )
		return false;

	script_image* image = new script_image ( );

	if ( !lua_read ( file.data, file.size, *image ) ) {

		delete image;

		return false;

	}

	uint64_t header = image->functions.empty ( ) ? 0 : image->functions [ 0 ].address;

	for ( const script_function& item : image->functions )
		header = item.address < header ? item.address : header;

	script_release ( file );
	file.script = image;
	file.type = format::LUA_CHUNK;
	file.arch = machine::LUA;
	file.imports.clear ( );
	file.exports.clear ( );
	file.modules.clear ( );
	script_layout ( file, header );

	base::writer line;

	if ( image->kind == script_kind::luajit )
		line.add ( L"LuaJIT 2." ).number ( image->minor - 1 );
	else
		line.add ( L"Lua 5." ).number ( image->minor );

	line.add ( L" bytecode with " ).number ( image->functions.count ( ) ).add ( image->functions.count ( ) == 1 ? L" function." : L" functions." );
	file.notes.push ( base::text ( line.text ( ) ) );

	return true;

}