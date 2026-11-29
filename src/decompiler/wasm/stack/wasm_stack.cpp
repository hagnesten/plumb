#include "decompiler/wasm/stack/wasm_stack.h"
#include "decompiler/builder/builder.h"
#include "wasm/decoder/decoder.h"
#include "base/leb/leb.h"

decompiler::wasm_value decompiler::wasm_class ( int64_t code ) {

	wasm_value made;

	switch ( code ) {

		case -0x01:
			made.size = 4;
			break;

		case -0x02:
			made.size = 8;
			break;

		case -0x03:
			made.size = 4;
			made.bits = FLOATING;
			break;

		case -0x04:
			made.size = 8;
			made.bits = FLOATING;
			break;

		case -0x05:
			made.size = 16;
			made.bits = FLOATING;
			break;

		default:
			made.size = 4;
			made.bits = POINTER;
			break;

	}

	return made;

}

int32_t decompiler::wasm_class_index ( wasm_value value ) {

	if ( value.bits & POINTER )
		return 5;

	if ( value.size == 16 )
		return 4;

	if ( value.bits & FLOATING )
		return value.size == 8 ? 3 : 2;

	return value.size == 8 ? 1 : 0;

}

bool decompiler::wasm_type_shape ( const loader::wasm_image& image, uint32_t type, wasm_shape& out ) {

	out = wasm_shape ( );

	if ( type >= image.types.size ( ) || image.types [ type ].form != 0x60 )
		return false;

	const loader::wasm_type& shape = image.types [ type ];

	out.params = static_cast < int32_t > ( shape.param_count );
	out.results = static_cast < int32_t > ( shape.result_count );
	out.param_at = shape.params;
	out.result_at = shape.results;

	if ( shape.result_count ) {

		uint64_t at = shape.results;

		for ( uint32_t i = 0; i < shape.result_count; i++ ) {

			if ( !wasm::read_typed ( image.data, image.size, at, out.single, out.single_heap ) )
				return false;

		}

	}

	return true;

}

bool decompiler::wasm_block_shape ( const loader::wasm_image& image, const wasm::operand& block, wasm_shape& out ) {

	out = wasm_shape ( );

	if ( block.value == -0x40 )
		return true;

	if ( block.value >= 0 )
		return wasm_type_shape ( image, static_cast < uint32_t > ( block.value ), out );

	out.results = 1;
	out.single = block.value;
	out.single_heap = static_cast < int64_t > ( block.extra );

	return true;

}

bool decompiler::wasm_global_class ( const loader::wasm_image& image, uint32_t index, wasm_value& out ) {

	if ( index >= image.global_types.size ( ) )
		return false;

	uint64_t at = image.global_types [ index ];
	int64_t code = 0;
	int64_t heap = 0;

	if ( !wasm::read_typed ( image.data, image.size, at, code, heap ) )
		return false;

	out = wasm_class ( code );

	return true;

}

bool decompiler::wasm_name_has ( const char* name, const char* part ) {

	for ( int32_t i = 0; name [ i ]; i++ ) {

		int32_t k = 0;

		while ( part [ k ] && name [ i + k ] == part [ k ] )
			k++;

		if ( !part [ k ] )
			return true;

	}

	return false;

}

bool decompiler::wasm_simd_arity ( const char* name, int32_t& pops ) {

	if ( wasm_name_has ( name, "const" ) ) {

		pops = 0;

		return true;

	}

	if ( wasm_name_has ( name, "store" ) ) {

		pops = 2;

		return true;

	}

	if ( wasm_name_has ( name, "load" ) ) {

		pops = wasm_name_has ( name, "_lane" ) ? 2 : 1;

		return true;

	}

	const char* const ternary [ 5 ] = { "bitselect", "relaxed_madd", "relaxed_nmadd", "laneselect", "_add_s" };

	for ( const char* part : ternary ) {

		if ( wasm_name_has ( name, part ) && !wasm_name_has ( name, "add_sat" ) ) {

			pops = 3;

			return true;

		}

	}

	const char* const unary [ 20 ] = { ".abs", ".neg", ".sqrt", ".ceil", ".floor", ".trunc", ".nearest", ".popcnt", "v128.not", "any_true", "all_true", "bitmask", "extend_", "extadd_pairwise", "convert", "demote", "promote", "splat", "extract_lane", "relaxed_trunc" };

	for ( const char* part : unary ) {

		if ( wasm_name_has ( name, part ) ) {

			pops = 1;

			return true;

		}

	}

	pops = 2;

	return true;

}

bool decompiler::wasm_numeric_arity ( uint32_t code, int32_t& pops, int32_t& pushes ) {

	pushes = 1;

	if ( code == 0x01 ) {

		pops = 0;
		pushes = 0;

		return true;

	}

	if ( code == 0x1A ) {

		pops = 1;
		pushes = 0;

		return true;

	}

	if ( code == 0x1B || code == 0x1C ) {

		pops = 3;

		return true;

	}

	if ( code >= 0x20 && code <= 0x26 ) {

		const int8_t taken [ 7 ] = { 0, 1, 1, 0, 1, 1, 2 };
		const int8_t given [ 7 ] = { 1, 0, 1, 1, 0, 1, 0 };

		pops = taken [ code - 0x20 ];
		pushes = given [ code - 0x20 ];

		return true;

	}

	if ( code >= 0x28 && code <= 0x35 ) {

		pops = 1;

		return true;

	}

	if ( code >= 0x36 && code <= 0x3E ) {

		pops = 2;
		pushes = 0;

		return true;

	}

	if ( code == 0x3F || ( code >= 0x41 && code <= 0x44 ) || code == 0xD0 || code == 0xD2 ) {

		pops = 0;

		return true;

	}

	if ( code == 0x40 || code == 0x45 || code == 0x50 || code == 0xD1 || code == 0xD4 ) {

		pops = 1;

		return true;

	}

	if ( code == 0xD3 ) {

		pops = 2;

		return true;

	}

	if ( code >= 0x46 && code <= 0xC4 ) {

		bool unary = ( code >= 0x67 && code <= 0x69 ) || ( code >= 0x79 && code <= 0x7B ) || ( code >= 0x8B && code <= 0x91 ) || ( code >= 0x99 && code <= 0x9F ) || code >= 0xA7;

		pops = unary ? 1 : 2;

		return true;

	}

	if ( code >= 0xFC0000 && code <= 0xFC0007 ) {

		pops = 1;

		return true;

	}

	switch ( code ) {

		case 0xFC0008:
		case 0xFC000A:
		case 0xFC000B:
		case 0xFC000C:
		case 0xFC000E:
		case 0xFC0011:
			pops = 3;
			pushes = 0;
			return true;

		case 0xFC0009:
		case 0xFC000D:
			pops = 0;
			pushes = 0;
			return true;

		case 0xFC000F:
			pops = 2;
			return true;

		case 0xFC0010:
			pops = 0;
			return true;

		case 0xFC0013:
		case 0xFC0014:
			pops = 4;
			pushes = 2;
			return true;

		case 0xFC0015:
		case 0xFC0016:
			pops = 2;
			pushes = 2;
			return true;

		case 0xFE0000:
			pops = 2;
			return true;

		case 0xFE0001:
		case 0xFE0002:
			pops = 3;
			return true;

		case 0xFE0003:
			pops = 0;
			pushes = 0;
			return true;

		default:
			break;

	}

	if ( code >= 0xFE0010 && code <= 0xFE0016 ) {

		pops = 1;

		return true;

	}

	if ( code >= 0xFE0017 && code <= 0xFE001D ) {

		pops = 2;
		pushes = 0;

		return true;

	}

	if ( code >= 0xFE001E && code <= 0xFE0047 ) {

		pops = 2;

		return true;

	}

	if ( code >= 0xFE0048 && code <= 0xFE004E ) {

		pops = 3;

		return true;

	}

	return false;

}

bool decompiler::wasm_arity ( const loader::wasm_image& image, const wasm::instruction& ins, int32_t& pops, int32_t& pushes ) {

	uint32_t code = ins.opcode;

	pops = 0;
	pushes = 1;

	if ( ins.kind == wasm::role::CALL || ins.kind == wasm::role::TAIL ) {

		wasm_shape shape;
		uint32_t type = ins.operands [ 0 ].type == wasm::kind::FUNCTION ? loader::wasm_function_type ( image, ins.operands [ 0 ].index ) : ins.operands [ 0 ].index;

		if ( !wasm_type_shape ( image, type, shape ) )
			return false;

		pops = shape.params + ( ins.operands [ 0 ].type == wasm::kind::FUNCTION ? 0 : 1 );
		pushes = shape.results;

		return true;

	}

	if ( ( code >> 16 ) == 0xFD ) {

		if ( !wasm_simd_arity ( ins.name, pops ) )
			return false;

		pushes = wasm_name_has ( ins.name, "store" ) ? 0 : 1;

		return true;

	}

	if ( ( code >> 16 ) == 0xFB ) {

		uint32_t sub = code & 0xFFFF;

		switch ( sub ) {

			case 0x00:

				if ( ins.operands [ 0 ].index >= image.types.size ( ) )
					return false;

				pops = static_cast < int32_t > ( image.types [ ins.operands [ 0 ].index ].field_count );

				return true;

			case 0x01:
			case 0x82:
				pops = 0;
				return true;

			case 0x05:
				pops = 2;
				pushes = 0;
				return true;

			case 0x08:
				pops = static_cast < int32_t > ( ins.operands [ 1 ].index );
				return true;

			case 0x0E:
				pops = 3;
				pushes = 0;
				return true;

			case 0x10:
			case 0x12:
			case 0x13:
				pops = 4;
				pushes = 0;
				return true;

			case 0x11:
				pops = 5;
				pushes = 0;
				return true;

			case 0x06:
			case 0x09:
			case 0x0A:
			case 0x0B:
			case 0x0C:
			case 0x0D:
			case 0x80:
			case 0x81:
			case 0x86:
			case 0x87:
			case 0x88:
			case 0x89:
			case 0x8B:
			case 0x8C:
			case 0x8D:
			case 0x8E:
			case 0x9A:
			case 0xA2:
			case 0xA3:
			case 0xA4:
			case 0xA8:
				pops = 2;
				return true;

			case 0x91:
			case 0x93:
			case 0x9C:
			case 0xB0:
			case 0xB1:
			case 0xB2:
			case 0xB3:
			case 0xB4:
			case 0xB5:
			case 0xB6:
			case 0xB7:
				pops = 3;
				return true;

			case 0x92:
			case 0x94:
			case 0x95:
				pops = 4;
				pushes = 2;
				return true;

			case 0x9B:
				pops = 4;
				return true;

			default:
				break;

		}

		if ( ( sub >= 0x02 && sub <= 0x04 ) || sub == 0x07 || sub == 0x0F || ( sub >= 0x14 && sub <= 0x17 ) || ( sub >= 0x1A && sub <= 0x1E ) || ( sub >= 0x83 && sub <= 0x85 ) || sub == 0x8A || sub == 0x90 || sub == 0x98 || sub == 0x99 || sub == 0xA0 || sub == 0xA1 || sub == 0xA9 ) {

			pops = 1;

			return true;

		}

		return false;

	}

	return wasm_numeric_arity ( code, pops, pushes );

}

int32_t decompiler::wasm_label_arity ( const wasm_level& level ) {

	return level.kind == wasm::role::LOOP ? level.params : level.results;

}

bool decompiler::wasm_measure ( const loader::wasm_image& image, uint32_t function, wasm_heights& out ) {

	out = wasm_heights ( );

	if ( function >= image.functions.size ( ) )
		return false;

	const loader::wasm_function& item = image.functions [ function ];
	wasm_shape signature;

	if ( !wasm_type_shape ( image, item.type, signature ) )
		return false;

	out.params = signature.params;
	out.results = signature.results;
	out.result = wasm_class ( signature.single );

	uint64_t at = signature.param_at;

	for ( int32_t i = 0; i < signature.params; i++ ) {

		int64_t code = 0;
		int64_t heap = 0;

		if ( !wasm::read_typed ( image.data, image.size, at, code, heap ) )
			return false;

		out.locals.push ( wasm_class ( code ) );

	}

	const uint8_t* data = image.data;
	uint64_t walk = item.body;
	uint32_t groups = 0;

	if ( !base::read_u32 ( data, item.end, walk, groups ) )
		return false;

	for ( uint32_t g = 0; g < groups; g++ ) {

		uint32_t repeat = 0;
		int64_t code = 0;
		int64_t heap = 0;

		if ( !base::read_u32 ( data, item.end, walk, repeat ) || !wasm::read_typed ( data, item.end, walk, code, heap ) || out.locals.size ( ) + repeat > 50000 )
			return false;

		for ( uint32_t k = 0; k < repeat; k++ )
			out.locals.push ( wasm_class ( code ) );

	}

	out.body = walk;

	base::list < wasm_level > levels;
	wasm_level& outer = levels.emplace ( );
	int32_t height = 0;

	outer.kind = wasm::role::LOCALS;
	outer.results = signature.results;

	auto target = [ & ] ( uint32_t depth, int32_t& base_out, int32_t& arity ) {

		if ( depth >= levels.size ( ) )
			return false;

		const wasm_level& level = levels [ levels.size ( ) - 1 - depth ];

		base_out = level.base;
		arity = level.kind == wasm::role::LOCALS ? level.results : wasm_label_arity ( level );

		return true;

	};

	while ( walk < item.end && !levels.empty ( ) ) {

		wasm::instruction ins;

		if ( !wasm::decode ( data + walk, static_cast < size_t > ( item.end - walk ), walk, ins ) )
			return false;

		wasm_step& step = out.steps.emplace ( );
		wasm_level& top = levels.back ( );

		step.address = walk;
		step.height = height;
		step.frame_base = top.base;
		step.frame_results = top.results;
		walk += ins.length;

		auto settle = [ & ] ( int32_t pops, int32_t pushes ) {

			height -= pops;

			if ( height < levels.back ( ).base )
				height = levels.back ( ).base;

			height += pushes;

		};

		switch ( ins.kind ) {

			case wasm::role::BLOCK:
			case wasm::role::LOOP:
			case wasm::role::IF:
			case wasm::role::TRY:
			case wasm::role::TRY_TABLE: {

				wasm_shape shape;

				if ( !wasm_block_shape ( image, ins.operands [ 0 ], shape ) )
					return false;

				if ( ins.kind == wasm::role::IF )
					settle ( 1, 0 );

				wasm_level made;

				made.kind = ins.kind;
				made.base = height - shape.params;
				made.params = shape.params;
				made.results = shape.results;

				if ( made.base < levels.back ( ).base )
					made.base = levels.back ( ).base;

				levels.push ( made );

				break;

			}

			case wasm::role::ELSE:
				height = top.base + top.params;
				top.dead = false;
				break;

			case wasm::role::CATCH: {

				int32_t pushed = 0;

				if ( ins.opcode == 0x07 ) {

					wasm_shape shape;
					uint32_t tag = ins.operands [ 0 ].index;

					if ( tag < image.tag_types.size ( ) && wasm_type_shape ( image, image.tag_types [ tag ], shape ) )
						pushed = shape.params;

				}

				height = top.base + pushed;
				top.dead = false;

				break;

			}

			case wasm::role::END:
			case wasm::role::DELEGATE:

				if ( levels.size ( ) == 1 ) {

					step.height = top.results;
					step.outermost = true;
					levels.pop ( );

					break;

				}

				step.height = top.base + top.results;
				height = top.base + top.results;
				levels.pop ( );

				break;

			case wasm::role::BREAK:
			case wasm::role::BREAK_IF: {

				int32_t base_value = 0;
				int32_t arity = 0;

				if ( ins.opcode == 0x0D )
					settle ( 1, 0 );

				if ( !target ( ins.operands [ 0 ].index, base_value, arity ) )
					return false;

				step.base = base_value;
				step.arity = arity;
				step.outermost = ins.operands [ 0 ].index + 1 == levels.size ( );

				if ( ins.opcode == 0x0C ) {

					height = levels.back ( ).base;
					levels.back ( ).dead = true;

				} else if ( ins.opcode == 0xD6 )
					settle ( 1, 0 );

				break;

			}

			case wasm::role::BREAK_TABLE: {

				settle ( 1, 0 );

				uint64_t list = ins.operands [ 0 ].at;

				step.first_target = out.bases.count ( );
				step.target_count = static_cast < int32_t > ( ins.operands [ 0 ].count ) + 1;

				for ( uint32_t k = 0; k <= ins.operands [ 0 ].count; k++ ) {

					uint32_t depth = ins.operands [ 1 ].index;
					int32_t base_value = 0;
					int32_t arity = 0;

					if ( k < ins.operands [ 0 ].count && !base::read_u32 ( ins.bytes, ins.length, list, depth ) )
						return false;

					if ( !target ( depth, base_value, arity ) )
						return false;

					out.bases.push ( depth + 1 == levels.size ( ) ? -1 : base_value );
					step.arity = arity;

				}

				height = levels.back ( ).base;
				levels.back ( ).dead = true;

				break;

			}

			case wasm::role::RETURN:
			case wasm::role::STOP: {

				if ( ins.opcode == 0x08 ) {

					wasm_shape shape;
					uint32_t tag = ins.operands [ 0 ].index;

					if ( tag < image.tag_types.size ( ) && wasm_type_shape ( image, image.tag_types [ tag ], shape ) )
						step.arity = shape.params;

				} else if ( ins.opcode == 0x0A )
					step.arity = 1;

				height = levels.back ( ).base;
				levels.back ( ).dead = true;

				break;

			}

			case wasm::role::TAIL: {

				int32_t pops = 0;
				int32_t pushes = 0;

				if ( !wasm_arity ( image, ins, pops, pushes ) )
					return false;

				step.arity = pops;
				height = levels.back ( ).base;
				levels.back ( ).dead = true;

				break;

			}

			default: {

				int32_t pops = 0;
				int32_t pushes = 0;

				if ( !wasm_arity ( image, ins, pops, pushes ) )
					return false;

				settle ( pops, pushes );

				break;

			}

		}

	}

	return true;

}

const decompiler::wasm_step* decompiler::wasm_step_at ( const wasm_heights& heights, uint64_t address ) {

	int32_t low = 0;
	int32_t high = heights.steps.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const wasm_step& item = heights.steps [ static_cast < size_t > ( middle ) ];

		if ( item.address == address )
			return &item;

		if ( item.address < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}
