#include "loader/crash/unwind/cfi/cfi.h"

void loader::crash_cfi_cursor ( const crash_view& view, const uint8_t* buffer, uint64_t size, uint64_t address, crash_cursor& out ) {

	out = crash_cursor ( );
	out.view = &view;
	out.buffer = buffer;
	out.buffer_size = size;
	out.buffer_address = address;
	out.big = view.big;

}

bool loader::crash_cfi_cie ( crash_cursor c, uint64_t at, bool debug, bool wide, cfi_cie& out ) {

	out = cfi_cie ( );
	c.at = at;

	uint64_t length = c.u32 ( );
	bool long_form = length == 0xFFFFFFFFull;

	if ( long_form )
		length = c.u64 ( );

	uint64_t start = c.at;
	uint64_t id = long_form ? c.u64 ( ) : c.u32 ( );
	uint64_t expected = debug ? ( long_form ? ~0ull : 0xFFFFFFFFull ) : 0;

	if ( !c.ok || !length || id != expected || length > 0x1000000 )
		return false;

	uint8_t version = c.u8 ( );
	char augmentation [ 16 ] = { };
	int32_t count = 0;

	for ( ;; ) {

		uint8_t ch = c.u8 ( );

		if ( !c.ok )
			return false;

		if ( !ch )
			break;

		if ( count < 15 )
			augmentation [ count++ ] = static_cast < char > ( ch );

	}

	if ( version >= 4 ) {

		c.u8 ( );
		c.u8 ( );

	}

	out.code_align = c.uleb ( );
	out.data_align = c.sleb ( );
	out.return_reg = version == 1 ? c.u8 ( ) : static_cast < int32_t > ( c.uleb ( ) );
	out.end = start + length;

	if ( augmentation [ 0 ] == 'z' ) {

		uint64_t size = c.uleb ( );
		uint64_t after = c.at + size;

		out.augmented = true;

		for ( int32_t i = 1; i < count && c.ok; i++ ) {

			if ( augmentation [ i ] == 'R' )
				out.fde_encoding = c.u8 ( );
			else if ( augmentation [ i ] == 'P' ) {

				uint8_t encoding = c.u8 ( );

				c.encoded ( static_cast < uint8_t > ( encoding & 0x7F ), wide, 0 );

			} else if ( augmentation [ i ] == 'L' )
				c.u8 ( );
			else if ( augmentation [ i ] == 'S' )
				out.signal = true;

		}

		c.at = after;

	} else if ( augmentation [ 0 ] == 'e' && augmentation [ 1 ] == 'h' )
		c.at += wide ? 8 : 4;

	out.instructions = c.at;

	return c.ok && out.instructions <= out.end;

}

bool loader::crash_cfi_fde ( crash_cursor c, uint64_t at, bool debug, bool wide, uint64_t bias, cfi_frame& out ) {

	out = cfi_frame ( );
	c.at = at;

	uint64_t length = c.u32 ( );
	bool long_form = length == 0xFFFFFFFFull;

	if ( long_form )
		length = c.u64 ( );

	uint64_t start = c.at;
	uint64_t id = long_form ? c.u64 ( ) : c.u32 ( );

	if ( !c.ok || !length || length > 0x1000000 )
		return false;

	if ( debug && id == ( long_form ? ~0ull : 0xFFFFFFFFull ) )
		return false;

	if ( !debug && !id )
		return false;

	uint64_t cie_at = debug ? id : start - id;

	if ( !crash_cfi_cie ( c, cie_at, debug, wide, out.cie ) )
		return false;

	if ( debug ) {

		out.begin = ( wide ? c.u64 ( ) : c.u32 ( ) ) + bias;
		out.range = wide ? c.u64 ( ) : c.u32 ( );

	} else {

		out.begin = c.encoded ( out.cie.fde_encoding, wide, 0 );
		out.range = c.encoded ( static_cast < uint8_t > ( out.cie.fde_encoding & 0x0F ), wide, 0 );

	}

	if ( out.cie.augmented ) {

		uint64_t size = c.uleb ( );

		c.at += size;

	}

	out.instructions = c.at;
	out.end = start + length;

	return c.ok && out.instructions <= out.end;

}

bool loader::crash_cfi_run ( crash_cursor c, uint64_t from, uint64_t to, const cfi_cie& cie, uint64_t location, uint64_t target, bool wide, const cfi_row& initial, cfi_row& row ) {

	cfi_row saved [ 8 ];
	int32_t depth = 0;

	c.at = from;

	auto column = [ & ] ( uint64_t reg ) -> cfi_column* {

		return reg < static_cast < uint64_t > ( crash_slots ) ? &row.columns [ reg ] : nullptr;

	};

	while ( c.at < to && c.ok ) {

		uint8_t op = c.u8 ( );
		uint8_t high = op & 0xC0;
		uint64_t advance = 0;
		bool moved = false;

		if ( high == 0x40 ) {

			advance = op & 0x3F;
			moved = true;

		} else if ( high == 0x80 ) {

			uint64_t offset = c.uleb ( );

			if ( cfi_column* item = column ( op & 0x3F ) ) {

				item->rule = cfi_rule::OFFSET;
				item->offset = static_cast < int64_t > ( offset ) * cie.data_align;

			}

		} else if ( high == 0xC0 ) {

			if ( cfi_column* item = column ( op & 0x3F ) )
				*item = initial.columns [ op & 0x3F ];

		} else {

			switch ( op ) {

				case 0x00:
					break;

				case 0x01:
					location = c.encoded ( cie.fde_encoding, wide, 0 );
					break;

				case 0x02:
					advance = c.u8 ( );
					moved = true;
					break;

				case 0x03:
					advance = c.u16 ( );
					moved = true;
					break;

				case 0x04:
					advance = c.u32 ( );
					moved = true;
					break;

				case 0x05:
				case 0x11:
				case 0x14:
				case 0x15:
				case 0x2F: {

					uint64_t reg = c.uleb ( );
					int64_t offset = op == 0x11 || op == 0x15 ? c.sleb ( ) * cie.data_align : static_cast < int64_t > ( c.uleb ( ) ) * cie.data_align;

					if ( op == 0x2F )
						offset = -offset;

					if ( cfi_column* item = column ( reg ) ) {

						item->rule = op == 0x14 || op == 0x15 ? cfi_rule::VALUE : cfi_rule::OFFSET;
						item->offset = offset;

					}

					break;

				}

				case 0x06: {

					uint64_t reg = c.uleb ( );

					if ( cfi_column* item = column ( reg ) )
						*item = initial.columns [ reg ];

					break;

				}

				case 0x07:
				case 0x08: {

					uint64_t reg = c.uleb ( );

					if ( cfi_column* item = column ( reg ) ) {

						item->rule = op == 0x07 ? cfi_rule::UNDEFINED : cfi_rule::SAME;
						item->offset = 0;

					}

					break;

				}

				case 0x09: {

					uint64_t reg = c.uleb ( );
					uint64_t other = c.uleb ( );

					if ( cfi_column* item = column ( reg ) ) {

						item->rule = other < static_cast < uint64_t > ( crash_slots ) ? cfi_rule::REGISTER : cfi_rule::UNDEFINED;
						item->reg = static_cast < int32_t > ( other );

					}

					break;

				}

				case 0x0A:

					if ( depth < 8 )
						saved [ depth++ ] = row;

					break;

				case 0x0B:

					if ( depth > 0 )
						row = saved [ --depth ];

					break;

				case 0x0C:
					row.cfa_reg = static_cast < int32_t > ( c.uleb ( ) );
					row.cfa_offset = static_cast < int64_t > ( c.uleb ( ) );
					row.cfa_expression = false;
					break;

				case 0x0D:
					row.cfa_reg = static_cast < int32_t > ( c.uleb ( ) );
					row.cfa_expression = false;
					break;

				case 0x0E:
					row.cfa_offset = static_cast < int64_t > ( c.uleb ( ) );
					break;

				case 0x0F: {

					uint64_t size = c.uleb ( );

					c.at += size;
					row.cfa_expression = true;

					break;

				}

				case 0x10:
				case 0x16: {

					uint64_t reg = c.uleb ( );
					uint64_t size = c.uleb ( );

					c.at += size;

					if ( cfi_column* item = column ( reg ) )
						item->rule = cfi_rule::UNDEFINED;

					break;

				}

				case 0x12:
					row.cfa_reg = static_cast < int32_t > ( c.uleb ( ) );
					row.cfa_offset = c.sleb ( ) * cie.data_align;
					row.cfa_expression = false;
					break;

				case 0x13:
					row.cfa_offset = c.sleb ( ) * cie.data_align;
					break;

				case 0x2D:
					break;

				case 0x2E:
					c.uleb ( );
					break;

				default:
					return false;

			}

		}

		if ( moved ) {

			location += advance * cie.code_align;

			if ( location > target )
				break;

		}

	}

	return c.ok;

}

bool loader::crash_cfi_apply ( const crash_view& view, machine arch, const cfi_row& row, int32_t return_reg, crash_regs& regs ) {

	if ( row.cfa_expression || row.cfa_reg < 0 || row.cfa_reg >= crash_slots || !regs.known [ row.cfa_reg ] || return_reg < 0 || return_reg >= crash_slots )
		return false;

	uint64_t cfa = regs.value [ row.cfa_reg ] + static_cast < uint64_t > ( row.cfa_offset );
	crash_regs next = regs;

	for ( int32_t i = 0; i < crash_slots; i++ ) {

		const cfi_column& item = row.columns [ i ];

		switch ( item.rule ) {

			case cfi_rule::OFFSET: {

				uint64_t value = 0;

				if ( !crash_load ( view, arch, cfa + static_cast < uint64_t > ( item.offset ), value ) ) {

					next.known [ i ] = false;

					break;

				}

				crash_set ( next, i, value );

				break;

			}

			case cfi_rule::VALUE:
				crash_set ( next, i, cfa + static_cast < uint64_t > ( item.offset ) );
				break;

			case cfi_rule::REGISTER:

				if ( regs.known [ item.reg ] )
					crash_set ( next, i, regs.value [ item.reg ] );
				else
					next.known [ i ] = false;

				break;

			case cfi_rule::UNDEFINED:
				next.known [ i ] = false;
				break;

			default:
				break;

		}

	}

	if ( !next.known [ return_reg ] || row.columns [ return_reg ].rule == cfi_rule::UNDEFINED )
		return false;

	uint64_t pc = next.value [ return_reg ];

	if ( arch == machine::ARM )
		pc &= ~1ull;

	crash_set ( next, crash_pc_slot ( arch ), pc );
	crash_set ( next, crash_sp_slot ( arch ), cfa );
	regs = next;

	return true;

}

bool loader::crash_cfi_header_lookup ( const crash_view& view, uint64_t header, uint64_t pc, bool wide, uint64_t& fde ) {

	crash_cursor c;

	crash_cfi_cursor ( view, nullptr, 0, 0, c );
	c.at = header;

	uint8_t version = c.u8 ( );
	uint8_t frame_encoding = c.u8 ( );
	uint8_t count_encoding = c.u8 ( );
	uint8_t table_encoding = c.u8 ( );

	if ( !c.ok || version != 1 || table_encoding == 0xFF )
		return false;

	c.encoded ( frame_encoding, wide, header );

	uint64_t count = c.encoded ( count_encoding, wide, header );
	uint64_t table = c.at;
	uint64_t width = 0;

	switch ( table_encoding & 0x0F ) {

		case 0x02:
		case 0x0A:
			width = 2;
			break;

		case 0x03:
		case 0x0B:
			width = 4;
			break;

		case 0x04:
		case 0x0C:
			width = 8;
			break;

		case 0x00:
			width = wide ? 8 : 4;
			break;

		default:
			return false;

	}

	if ( !c.ok || !count || count > 0x1000000 )
		return false;

	int64_t low = 0;
	int64_t high = static_cast < int64_t > ( count ) - 1;
	int64_t best = -1;

	while ( low <= high ) {

		int64_t middle = ( low + high ) / 2;

		c.at = table + static_cast < uint64_t > ( middle ) * width * 2;

		uint64_t start = c.encoded ( table_encoding, wide, header );

		if ( !c.ok )
			return false;

		if ( start <= pc ) {

			best = middle;
			low = middle + 1;

		} else
			high = middle - 1;

	}

	if ( best < 0 )
		return false;

	c.at = table + static_cast < uint64_t > ( best ) * width * 2 + width;
	fde = c.encoded ( table_encoding, wide, header );

	return c.ok;

}

bool loader::crash_cfi_debug_lookup ( const crash_view& view, const crash_module& module, uint64_t pc, bool wide, cfi_frame& out ) {

	if ( module.debug_frame.empty ( ) )
		return false;

	crash_cursor c;
	uint64_t size = module.debug_frame.size ( );
	uint64_t at = 0;

	crash_cfi_cursor ( view, module.debug_frame.data ( ), size, 0, c );

	while ( at + 4 <= size ) {

		c.at = at;

		uint64_t length = c.u32 ( );
		uint64_t header = 4;

		if ( length == 0xFFFFFFFFull ) {

			length = c.u64 ( );
			header = 12;

		}

		if ( !length || !c.ok || length > size - at - header )
			return false;

		if ( crash_cfi_fde ( c, at, true, wide, module.debug_frame_bias, out ) && pc >= out.begin && pc - out.begin < out.range )
			return true;

		at += header + length;

	}

	return false;

}

bool loader::crash_cfi_evaluate ( crash_cursor c, const cfi_frame& frame, bool debug, bool wide, uint64_t target, cfi_row& row ) {

	cfi_row initial;
	cfi_cie cie = frame.cie;

	if ( debug )
		cie.fde_encoding = static_cast < uint8_t > ( wide ? 0x04 : 0x03 );

	if ( !crash_cfi_run ( c, cie.instructions, cie.end, cie, 0, ~0ull, wide, initial, initial ) )
		return false;

	row = initial;

	return crash_cfi_run ( c, frame.instructions, frame.end, cie, frame.begin, target, wide, initial, row );

}

int32_t loader::crash_unwind_cfi ( const crash_view& view, const crash_module& module, machine arch, uint64_t header, uint64_t lookup, crash_regs& regs ) {

	bool wide = crash_arch_wide ( arch );
	cfi_frame frame;
	cfi_row row;
	crash_cursor c;
	bool debug = false;
	bool found = false;
	uint64_t fde = 0;

	crash_cfi_cursor ( view, nullptr, 0, 0, c );

	if ( header && crash_cfi_header_lookup ( view, header, lookup, wide, fde ) && crash_cfi_fde ( c, fde, false, wide, 0, frame ) && lookup >= frame.begin && lookup - frame.begin < frame.range )
		found = true;

	if ( !found && crash_cfi_debug_lookup ( view, module, lookup, wide, frame ) ) {

		crash_cfi_cursor ( view, module.debug_frame.data ( ), module.debug_frame.size ( ), 0, c );
		debug = true;
		found = true;

	}

	if ( !found )
		return 0;

	if ( !crash_cfi_evaluate ( c, frame, debug, wide, lookup, row ) || !crash_cfi_apply ( view, arch, row, frame.cie.return_reg, regs ) )
		return -1;

	return 1;

}
