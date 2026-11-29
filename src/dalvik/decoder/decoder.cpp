#include "dalvik/decoder/decoder.h"

const dalvik::opcode_info dalvik::opcodes [ 256 ] = {
	{ "nop", format::F10X, reference::NONE, flow::NONE },
	{ "move", format::F12X, reference::NONE, flow::NONE },
	{ "move/from16", format::F22X, reference::NONE, flow::NONE },
	{ "move/16", format::F32X, reference::NONE, flow::NONE },
	{ "move-wide", format::F12X, reference::NONE, flow::NONE },
	{ "move-wide/from16", format::F22X, reference::NONE, flow::NONE },
	{ "move-wide/16", format::F32X, reference::NONE, flow::NONE },
	{ "move-object", format::F12X, reference::NONE, flow::NONE },
	{ "move-object/from16", format::F22X, reference::NONE, flow::NONE },
	{ "move-object/16", format::F32X, reference::NONE, flow::NONE },
	{ "move-result", format::F11X, reference::NONE, flow::NONE },
	{ "move-result-wide", format::F11X, reference::NONE, flow::NONE },
	{ "move-result-object", format::F11X, reference::NONE, flow::NONE },
	{ "move-exception", format::F11X, reference::NONE, flow::NONE },
	{ "return-void", format::F10X, reference::NONE, flow::RETURN },
	{ "return", format::F11X, reference::NONE, flow::RETURN },
	{ "return-wide", format::F11X, reference::NONE, flow::RETURN },
	{ "return-object", format::F11X, reference::NONE, flow::RETURN },
	{ "const/4", format::F11N, reference::NONE, flow::NONE },
	{ "const/16", format::F21S, reference::NONE, flow::NONE },
	{ "const", format::F31I, reference::NONE, flow::NONE },
	{ "const/high16", format::F21H, reference::NONE, flow::NONE },
	{ "const-wide/16", format::F21S, reference::NONE, flow::NONE },
	{ "const-wide/32", format::F31I, reference::NONE, flow::NONE },
	{ "const-wide", format::F51L, reference::NONE, flow::NONE },
	{ "const-wide/high16", format::F21H, reference::NONE, flow::NONE },
	{ "const-string", format::F21C, reference::STRING, flow::NONE },
	{ "const-string/jumbo", format::F31C, reference::STRING, flow::NONE },
	{ "const-class", format::F21C, reference::TYPE, flow::NONE },
	{ "monitor-enter", format::F11X, reference::NONE, flow::NONE },
	{ "monitor-exit", format::F11X, reference::NONE, flow::NONE },
	{ "check-cast", format::F21C, reference::TYPE, flow::NONE },
	{ "instance-of", format::F22C, reference::TYPE, flow::NONE },
	{ "array-length", format::F12X, reference::NONE, flow::NONE },
	{ "new-instance", format::F21C, reference::TYPE, flow::NONE },
	{ "new-array", format::F22C, reference::TYPE, flow::NONE },
	{ "filled-new-array", format::F35C, reference::TYPE, flow::NONE },
	{ "filled-new-array/range", format::F3RC, reference::TYPE, flow::NONE },
	{ "fill-array-data", format::F31T, reference::NONE, flow::NONE },
	{ "throw", format::F11X, reference::NONE, flow::STOP },
	{ "goto", format::F10T, reference::NONE, flow::JUMP },
	{ "goto/16", format::F20T, reference::NONE, flow::JUMP },
	{ "goto/32", format::F30T, reference::NONE, flow::JUMP },
	{ "packed-switch", format::F31T, reference::NONE, flow::BRANCH },
	{ "sparse-switch", format::F31T, reference::NONE, flow::BRANCH },
	{ "cmpl-float", format::F23X, reference::NONE, flow::NONE },
	{ "cmpg-float", format::F23X, reference::NONE, flow::NONE },
	{ "cmpl-double", format::F23X, reference::NONE, flow::NONE },
	{ "cmpg-double", format::F23X, reference::NONE, flow::NONE },
	{ "cmp-long", format::F23X, reference::NONE, flow::NONE },
	{ "if-eq", format::F22T, reference::NONE, flow::BRANCH },
	{ "if-ne", format::F22T, reference::NONE, flow::BRANCH },
	{ "if-lt", format::F22T, reference::NONE, flow::BRANCH },
	{ "if-ge", format::F22T, reference::NONE, flow::BRANCH },
	{ "if-gt", format::F22T, reference::NONE, flow::BRANCH },
	{ "if-le", format::F22T, reference::NONE, flow::BRANCH },
	{ "if-eqz", format::F21T, reference::NONE, flow::BRANCH },
	{ "if-nez", format::F21T, reference::NONE, flow::BRANCH },
	{ "if-ltz", format::F21T, reference::NONE, flow::BRANCH },
	{ "if-gez", format::F21T, reference::NONE, flow::BRANCH },
	{ "if-gtz", format::F21T, reference::NONE, flow::BRANCH },
	{ "if-lez", format::F21T, reference::NONE, flow::BRANCH },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ "aget", format::F23X, reference::NONE, flow::NONE },
	{ "aget-wide", format::F23X, reference::NONE, flow::NONE },
	{ "aget-object", format::F23X, reference::NONE, flow::NONE },
	{ "aget-boolean", format::F23X, reference::NONE, flow::NONE },
	{ "aget-byte", format::F23X, reference::NONE, flow::NONE },
	{ "aget-char", format::F23X, reference::NONE, flow::NONE },
	{ "aget-short", format::F23X, reference::NONE, flow::NONE },
	{ "aput", format::F23X, reference::NONE, flow::NONE },
	{ "aput-wide", format::F23X, reference::NONE, flow::NONE },
	{ "aput-object", format::F23X, reference::NONE, flow::NONE },
	{ "aput-boolean", format::F23X, reference::NONE, flow::NONE },
	{ "aput-byte", format::F23X, reference::NONE, flow::NONE },
	{ "aput-char", format::F23X, reference::NONE, flow::NONE },
	{ "aput-short", format::F23X, reference::NONE, flow::NONE },
	{ "iget", format::F22C, reference::FIELD, flow::NONE },
	{ "iget-wide", format::F22C, reference::FIELD, flow::NONE },
	{ "iget-object", format::F22C, reference::FIELD, flow::NONE },
	{ "iget-boolean", format::F22C, reference::FIELD, flow::NONE },
	{ "iget-byte", format::F22C, reference::FIELD, flow::NONE },
	{ "iget-char", format::F22C, reference::FIELD, flow::NONE },
	{ "iget-short", format::F22C, reference::FIELD, flow::NONE },
	{ "iput", format::F22C, reference::FIELD, flow::NONE },
	{ "iput-wide", format::F22C, reference::FIELD, flow::NONE },
	{ "iput-object", format::F22C, reference::FIELD, flow::NONE },
	{ "iput-boolean", format::F22C, reference::FIELD, flow::NONE },
	{ "iput-byte", format::F22C, reference::FIELD, flow::NONE },
	{ "iput-char", format::F22C, reference::FIELD, flow::NONE },
	{ "iput-short", format::F22C, reference::FIELD, flow::NONE },
	{ "sget", format::F21C, reference::FIELD, flow::NONE },
	{ "sget-wide", format::F21C, reference::FIELD, flow::NONE },
	{ "sget-object", format::F21C, reference::FIELD, flow::NONE },
	{ "sget-boolean", format::F21C, reference::FIELD, flow::NONE },
	{ "sget-byte", format::F21C, reference::FIELD, flow::NONE },
	{ "sget-char", format::F21C, reference::FIELD, flow::NONE },
	{ "sget-short", format::F21C, reference::FIELD, flow::NONE },
	{ "sput", format::F21C, reference::FIELD, flow::NONE },
	{ "sput-wide", format::F21C, reference::FIELD, flow::NONE },
	{ "sput-object", format::F21C, reference::FIELD, flow::NONE },
	{ "sput-boolean", format::F21C, reference::FIELD, flow::NONE },
	{ "sput-byte", format::F21C, reference::FIELD, flow::NONE },
	{ "sput-char", format::F21C, reference::FIELD, flow::NONE },
	{ "sput-short", format::F21C, reference::FIELD, flow::NONE },
	{ "invoke-virtual", format::F35C, reference::METHOD, flow::CALL },
	{ "invoke-super", format::F35C, reference::METHOD, flow::CALL },
	{ "invoke-direct", format::F35C, reference::METHOD, flow::CALL },
	{ "invoke-static", format::F35C, reference::METHOD, flow::CALL },
	{ "invoke-interface", format::F35C, reference::METHOD, flow::CALL },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ "invoke-virtual/range", format::F3RC, reference::METHOD, flow::CALL },
	{ "invoke-super/range", format::F3RC, reference::METHOD, flow::CALL },
	{ "invoke-direct/range", format::F3RC, reference::METHOD, flow::CALL },
	{ "invoke-static/range", format::F3RC, reference::METHOD, flow::CALL },
	{ "invoke-interface/range", format::F3RC, reference::METHOD, flow::CALL },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ "neg-int", format::F12X, reference::NONE, flow::NONE },
	{ "not-int", format::F12X, reference::NONE, flow::NONE },
	{ "neg-long", format::F12X, reference::NONE, flow::NONE },
	{ "not-long", format::F12X, reference::NONE, flow::NONE },
	{ "neg-float", format::F12X, reference::NONE, flow::NONE },
	{ "neg-double", format::F12X, reference::NONE, flow::NONE },
	{ "int-to-long", format::F12X, reference::NONE, flow::NONE },
	{ "int-to-float", format::F12X, reference::NONE, flow::NONE },
	{ "int-to-double", format::F12X, reference::NONE, flow::NONE },
	{ "long-to-int", format::F12X, reference::NONE, flow::NONE },
	{ "long-to-float", format::F12X, reference::NONE, flow::NONE },
	{ "long-to-double", format::F12X, reference::NONE, flow::NONE },
	{ "float-to-int", format::F12X, reference::NONE, flow::NONE },
	{ "float-to-long", format::F12X, reference::NONE, flow::NONE },
	{ "float-to-double", format::F12X, reference::NONE, flow::NONE },
	{ "double-to-int", format::F12X, reference::NONE, flow::NONE },
	{ "double-to-long", format::F12X, reference::NONE, flow::NONE },
	{ "double-to-float", format::F12X, reference::NONE, flow::NONE },
	{ "int-to-byte", format::F12X, reference::NONE, flow::NONE },
	{ "int-to-char", format::F12X, reference::NONE, flow::NONE },
	{ "int-to-short", format::F12X, reference::NONE, flow::NONE },
	{ "add-int", format::F23X, reference::NONE, flow::NONE },
	{ "sub-int", format::F23X, reference::NONE, flow::NONE },
	{ "mul-int", format::F23X, reference::NONE, flow::NONE },
	{ "div-int", format::F23X, reference::NONE, flow::NONE },
	{ "rem-int", format::F23X, reference::NONE, flow::NONE },
	{ "and-int", format::F23X, reference::NONE, flow::NONE },
	{ "or-int", format::F23X, reference::NONE, flow::NONE },
	{ "xor-int", format::F23X, reference::NONE, flow::NONE },
	{ "shl-int", format::F23X, reference::NONE, flow::NONE },
	{ "shr-int", format::F23X, reference::NONE, flow::NONE },
	{ "ushr-int", format::F23X, reference::NONE, flow::NONE },
	{ "add-long", format::F23X, reference::NONE, flow::NONE },
	{ "sub-long", format::F23X, reference::NONE, flow::NONE },
	{ "mul-long", format::F23X, reference::NONE, flow::NONE },
	{ "div-long", format::F23X, reference::NONE, flow::NONE },
	{ "rem-long", format::F23X, reference::NONE, flow::NONE },
	{ "and-long", format::F23X, reference::NONE, flow::NONE },
	{ "or-long", format::F23X, reference::NONE, flow::NONE },
	{ "xor-long", format::F23X, reference::NONE, flow::NONE },
	{ "shl-long", format::F23X, reference::NONE, flow::NONE },
	{ "shr-long", format::F23X, reference::NONE, flow::NONE },
	{ "ushr-long", format::F23X, reference::NONE, flow::NONE },
	{ "add-float", format::F23X, reference::NONE, flow::NONE },
	{ "sub-float", format::F23X, reference::NONE, flow::NONE },
	{ "mul-float", format::F23X, reference::NONE, flow::NONE },
	{ "div-float", format::F23X, reference::NONE, flow::NONE },
	{ "rem-float", format::F23X, reference::NONE, flow::NONE },
	{ "add-double", format::F23X, reference::NONE, flow::NONE },
	{ "sub-double", format::F23X, reference::NONE, flow::NONE },
	{ "mul-double", format::F23X, reference::NONE, flow::NONE },
	{ "div-double", format::F23X, reference::NONE, flow::NONE },
	{ "rem-double", format::F23X, reference::NONE, flow::NONE },
	{ "add-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "sub-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "mul-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "div-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "rem-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "and-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "or-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "xor-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "shl-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "shr-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "ushr-int/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "add-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "sub-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "mul-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "div-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "rem-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "and-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "or-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "xor-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "shl-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "shr-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "ushr-long/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "add-float/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "sub-float/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "mul-float/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "div-float/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "rem-float/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "add-double/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "sub-double/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "mul-double/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "div-double/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "rem-double/2addr", format::F12X, reference::NONE, flow::NONE },
	{ "add-int/lit16", format::F22S, reference::NONE, flow::NONE },
	{ "rsub-int", format::F22S, reference::NONE, flow::NONE },
	{ "mul-int/lit16", format::F22S, reference::NONE, flow::NONE },
	{ "div-int/lit16", format::F22S, reference::NONE, flow::NONE },
	{ "rem-int/lit16", format::F22S, reference::NONE, flow::NONE },
	{ "and-int/lit16", format::F22S, reference::NONE, flow::NONE },
	{ "or-int/lit16", format::F22S, reference::NONE, flow::NONE },
	{ "xor-int/lit16", format::F22S, reference::NONE, flow::NONE },
	{ "add-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "rsub-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "mul-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "div-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "rem-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "and-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "or-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "xor-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "shl-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "shr-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ "ushr-int/lit8", format::F22B, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ nullptr, format::F10X, reference::NONE, flow::NONE },
	{ "invoke-polymorphic", format::F45CC, reference::METHOD, flow::CALL },
	{ "invoke-polymorphic/range", format::F4RCC, reference::METHOD, flow::CALL },
	{ "invoke-custom", format::F35C, reference::CALL_SITE, flow::CALL },
	{ "invoke-custom/range", format::F3RC, reference::CALL_SITE, flow::CALL },
	{ "const-method-handle", format::F21C, reference::METHOD_HANDLE, flow::NONE },
	{ "const-method-type", format::F21C, reference::PROTO, flow::NONE },
};

uint16_t dalvik::unit ( const uint8_t* bytes, uint64_t index ) {

	return static_cast < uint16_t > ( bytes [ index * 2 ] | ( bytes [ index * 2 + 1 ] << 8 ) );

}

uint32_t dalvik::word ( const uint8_t* bytes, uint64_t index ) {

	return static_cast < uint32_t > ( unit ( bytes, index ) ) | ( static_cast < uint32_t > ( unit ( bytes, index + 1 ) ) << 16 );

}

int32_t dalvik::read_int ( const uint8_t* bytes, uint64_t offset ) {

	return static_cast < int32_t > ( static_cast < uint32_t > ( bytes [ offset ] ) | ( static_cast < uint32_t > ( bytes [ offset + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ offset + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ offset + 3 ] ) << 24 ) );

}

void dalvik::put_reg ( instruction& out, uint32_t reg ) {

	operand& item = out.operands [ out.count++ ];

	item.type = kind::REG;
	item.reg = static_cast < uint16_t > ( reg );

}

void dalvik::put_value ( instruction& out, kind type, int64_t value ) {

	operand& item = out.operands [ out.count++ ];

	item.type = type;
	item.value = value;

}

void dalvik::put_index ( instruction& out, kind type, uint32_t index ) {

	operand& item = out.operands [ out.count++ ];

	item.type = type;
	item.index = index;

}

void dalvik::put_branch ( instruction& out, int64_t units ) {

	put_value ( out, kind::BRANCH, static_cast < int64_t > ( out.address ) + units * 2 );

}

dalvik::kind dalvik::reference_kind ( reference ref ) {

	switch ( ref ) {

		case reference::STRING:
			return kind::STRING;

		case reference::TYPE:
			return kind::TYPE;

		case reference::FIELD:
			return kind::FIELD;

		case reference::METHOD:
			return kind::METHOD;

		case reference::PROTO:
			return kind::PROTO;

		case reference::CALL_SITE:
			return kind::CALL_SITE;

		case reference::METHOD_HANDLE:
			return kind::METHOD_HANDLE;

		default:
			return kind::NONE;

	}

}

uint32_t dalvik::format_units ( format shape ) {

	switch ( shape ) {

		case format::F10X:
		case format::F12X:
		case format::F11N:
		case format::F11X:
		case format::F10T:
			return 1;

		case format::F20T:
		case format::F22X:
		case format::F21T:
		case format::F21S:
		case format::F21H:
		case format::F21C:
		case format::F23X:
		case format::F22B:
		case format::F22T:
		case format::F22S:
		case format::F22C:
			return 2;

		case format::F30T:
		case format::F32X:
		case format::F31I:
		case format::F31T:
		case format::F31C:
		case format::F35C:
		case format::F3RC:
			return 3;

		case format::F45CC:
		case format::F4RCC:
			return 4;

		case format::F51L:
			return 5;

		default:
			return 1;

	}

}

uint64_t dalvik::payload_length ( const uint8_t* bytes, uint64_t size ) {

	if ( size < 8 )
		return 0;

	uint16_t ident = unit ( bytes, 0 );
	uint64_t count = unit ( bytes, 1 );
	uint64_t length = 0;

	switch ( ident ) {

		case 0x0100:
			length = 8 + count * 4;
			break;

		case 0x0200:
			length = 4 + count * 8;
			break;

		case 0x0300: {

			uint64_t width = count;
			uint64_t total = word ( bytes, 2 );

			length = 8 + width * total;
			length = ( length + 1 ) & ~1ull;

			if ( !width || width > 8 )
				return 0;

			break;

		}

		default:
			return 0;

	}

	return length <= size ? length : 0;

}

bool dalvik::decode_piece ( const uint8_t* payload, uint64_t size, const payload_piece& where, uint64_t address, instruction& out ) {

	out = instruction ( );
	out.address = address;
	out.shape = format::PAYLOAD;

	uint64_t total = payload_length ( payload, size );

	if ( !total || address < where.start || address >= where.start + total )
		return false;

	uint64_t offset = address - where.start;
	uint16_t ident = unit ( payload, 0 );
	uint32_t count = unit ( payload, 1 );
	auto target = [ & ] ( uint64_t at ) {

		return where.owner ? static_cast < int64_t > ( where.owner ) + static_cast < int64_t > ( read_int ( payload, at ) ) * 2 : 0;

	};

	out.opcode = ident;

	if ( ident == 0x0100 ) {

		if ( !offset ) {

			out.name = ".packed-switch";
			out.part = piece::PACKED_HEAD;
			out.length = 8;
			put_value ( out, kind::KEY, read_int ( payload, 4 ) );

			return true;

		}

		if ( offset < 8 || ( offset - 8 ) % 4 )
			return false;

		uint64_t index = ( offset - 8 ) / 4;

		out.name = ".case";
		out.part = piece::PACKED_CASE;
		out.length = 4;
		put_value ( out, kind::KEY, static_cast < int64_t > ( read_int ( payload, 4 ) ) + static_cast < int64_t > ( index ) );

		if ( where.owner )
			put_value ( out, kind::BRANCH, target ( offset ) );

		return true;

	}

	if ( ident == 0x0200 ) {

		if ( !offset ) {

			out.name = ".sparse-switch";
			out.part = piece::SPARSE_HEAD;
			out.length = 4;
			put_value ( out, kind::LITERAL, count );

			return true;

		}

		if ( offset < 4 || ( offset - 4 ) % 4 )
			return false;

		uint64_t index = ( offset - 4 ) / 4;

		out.length = 4;

		if ( index < count ) {

			out.name = ".case";
			out.part = piece::SPARSE_KEY;
			put_value ( out, kind::KEY, read_int ( payload, offset ) );

			if ( where.owner )
				put_value ( out, kind::BRANCH, target ( offset + static_cast < uint64_t > ( count ) * 4 ) );

			return true;

		}

		out.name = ".target";
		out.part = piece::SPARSE_TARGET;

		if ( where.owner )
			put_value ( out, kind::BRANCH, target ( offset ) );

		return true;

	}

	if ( ident == 0x0300 ) {

		uint32_t width = count;
		uint32_t elements = word ( payload, 2 );

		if ( !offset ) {

			out.name = ".array-data";
			out.part = piece::ARRAY_HEAD;
			out.length = 8;
			put_value ( out, kind::LITERAL, width );

			return true;

		}

		if ( offset < 8 || ( offset - 8 ) % width )
			return false;

		uint64_t index = ( offset - 8 ) / width;

		if ( index >= elements )
			return false;

		uint64_t raw = 0;

		for ( uint32_t b = 0; b < width; b++ )
			raw |= static_cast < uint64_t > ( payload [ offset + b ] ) << ( b * 8 );

		int32_t shift = 64 - static_cast < int32_t > ( width ) * 8;
		operand& item = out.operands [ out.count++ ];

		item.type = kind::ELEMENT;
		item.width = static_cast < uint8_t > ( width );
		item.value = shift ? static_cast < int64_t > ( raw << shift ) >> shift : static_cast < int64_t > ( raw );
		out.name = ".element";
		out.part = piece::ARRAY_ITEM;
		out.length = width;

		if ( index + 1 == elements )
			out.length = static_cast < uint32_t > ( total - offset );

		return true;

	}

	return false;

}

bool dalvik::decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out ) {

	out = instruction ( );
	out.address = address;

	if ( size < 2 )
		return false;

	uint16_t first = unit ( bytes, 0 );
	uint8_t op = static_cast < uint8_t > ( first & 0xFF );
	uint32_t high = first >> 8;

	if ( op == 0 && high >= 1 && high <= 3 ) {

		payload_piece where;

		where.start = address;

		return decode_piece ( bytes, size, where, address, out );

	}

	const opcode_info& info = opcodes [ op ];

	if ( !info.name )
		return false;

	uint32_t units = format_units ( info.shape );

	if ( static_cast < uint64_t > ( units ) * 2 > size )
		return false;

	out.name = info.name;
	out.opcode = op;
	out.shape = info.shape;
	out.length = units * 2;
	out.control = info.control;
	out.conditional = info.control == flow::BRANCH;

	bool wide = op == 0x16 || op == 0x17 || op == 0x18 || op == 0x19;
	kind literal = wide ? kind::WIDE : kind::LITERAL;
	kind indexed = reference_kind ( info.ref );
	uint32_t a = high & 0xF;
	uint32_t b = high >> 4;

	switch ( info.shape ) {

		case format::F10X:

			if ( high )
				return op == 0 ? false : true;

			break;

		case format::F12X:
			put_reg ( out, a );
			put_reg ( out, b );
			break;

		case format::F11N:
			put_reg ( out, a );
			put_value ( out, literal, static_cast < int64_t > ( static_cast < int32_t > ( b << 28 ) >> 28 ) );
			break;

		case format::F11X:
			put_reg ( out, high );
			break;

		case format::F10T:
			put_branch ( out, static_cast < int8_t > ( high ) );
			break;

		case format::F20T:
			put_branch ( out, static_cast < int16_t > ( unit ( bytes, 1 ) ) );
			break;

		case format::F22X:
			put_reg ( out, high );
			put_reg ( out, unit ( bytes, 1 ) );
			break;

		case format::F21T:
			put_reg ( out, high );
			put_branch ( out, static_cast < int16_t > ( unit ( bytes, 1 ) ) );
			break;

		case format::F21S:
			put_reg ( out, high );
			put_value ( out, literal, static_cast < int16_t > ( unit ( bytes, 1 ) ) );
			break;

		case format::F21H:
			put_reg ( out, high );

			if ( wide )
				put_value ( out, literal, static_cast < int64_t > ( static_cast < uint64_t > ( unit ( bytes, 1 ) ) << 48 ) );
			else
				put_value ( out, literal, static_cast < int32_t > ( static_cast < uint32_t > ( unit ( bytes, 1 ) ) << 16 ) );

			break;

		case format::F21C:
			put_reg ( out, high );
			put_index ( out, indexed, unit ( bytes, 1 ) );
			break;

		case format::F23X: {

			uint16_t second = unit ( bytes, 1 );

			put_reg ( out, high );
			put_reg ( out, second & 0xFF );
			put_reg ( out, second >> 8 );

			break;

		}

		case format::F22B: {

			uint16_t second = unit ( bytes, 1 );

			put_reg ( out, high );
			put_reg ( out, second & 0xFF );
			put_value ( out, kind::LITERAL, static_cast < int8_t > ( second >> 8 ) );

			break;

		}

		case format::F22T:
			put_reg ( out, a );
			put_reg ( out, b );
			put_branch ( out, static_cast < int16_t > ( unit ( bytes, 1 ) ) );
			break;

		case format::F22S:
			put_reg ( out, a );
			put_reg ( out, b );
			put_value ( out, kind::LITERAL, static_cast < int16_t > ( unit ( bytes, 1 ) ) );
			break;

		case format::F22C:
			put_reg ( out, a );
			put_reg ( out, b );
			put_index ( out, indexed, unit ( bytes, 1 ) );
			break;

		case format::F30T:
			put_branch ( out, static_cast < int32_t > ( word ( bytes, 1 ) ) );
			break;

		case format::F32X:
			put_reg ( out, unit ( bytes, 1 ) );
			put_reg ( out, unit ( bytes, 2 ) );
			break;

		case format::F31I:
			put_reg ( out, high );
			put_value ( out, literal, static_cast < int32_t > ( word ( bytes, 1 ) ) );
			break;

		case format::F31T:
			put_reg ( out, high );
			put_value ( out, kind::BRANCH, static_cast < int64_t > ( address ) + static_cast < int64_t > ( static_cast < int32_t > ( word ( bytes, 1 ) ) ) * 2 );
			out.operands [ 1 ].width = 1;
			break;

		case format::F31C:
			put_reg ( out, high );
			put_index ( out, indexed, word ( bytes, 1 ) );
			break;

		case format::F35C:
		case format::F45CC: {

			uint32_t total = high >> 4;
			uint16_t regs = unit ( bytes, 2 );
			operand& list = out.operands [ out.count++ ];

			if ( total > 5 )
				return false;

			list.type = kind::LIST;
			list.count = static_cast < uint8_t > ( total );

			for ( uint32_t i = 0; i < total && i < 4; i++ )
				list.regs [ i ] = static_cast < uint16_t > ( ( regs >> ( i * 4 ) ) & 0xF );

			if ( total == 5 )
				list.regs [ 4 ] = static_cast < uint16_t > ( high & 0xF );

			put_index ( out, indexed, unit ( bytes, 1 ) );

			if ( info.shape == format::F45CC )
				put_index ( out, kind::PROTO, unit ( bytes, 3 ) );

			break;

		}

		case format::F3RC:
		case format::F4RCC: {

			operand& list = out.operands [ out.count++ ];

			list.type = kind::RANGE;
			list.count = static_cast < uint8_t > ( high );
			list.reg = unit ( bytes, 2 );
			put_index ( out, indexed, unit ( bytes, 1 ) );

			if ( info.shape == format::F4RCC )
				put_index ( out, kind::PROTO, unit ( bytes, 3 ) );

			break;

		}

		case format::F51L: {

			uint64_t value = static_cast < uint64_t > ( word ( bytes, 1 ) ) | ( static_cast < uint64_t > ( word ( bytes, 3 ) ) << 32 );

			put_reg ( out, high );
			put_value ( out, kind::WIDE, static_cast < int64_t > ( value ) );

			break;

		}

		default:
			break;

	}

	return true;

}
