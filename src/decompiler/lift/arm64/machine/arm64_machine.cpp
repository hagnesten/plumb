#include "decompiler/lift/arm64/machine/arm64_machine.h"
#include "decompiler/lift/arm64/callees/arm64_callees.h"
#include "decompiler/lift/arm64/vectors/arm64_vectors.h"
#include "decompiler/lift/arm64/neon/arm64_neon.h"
#include "decompiler/lift/arm64/abi/arm64_abi.h"
#include "decompiler/lift/flags/flags.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/lift/divisions/divisions.h"
#include "decompiler/lift/syscalls/syscalls.h"
#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "arm64/printer/printer.h"
#include "base/strings/strings.h"

const int32_t decompiler::a64_x86_codes [ 14 ] = { 4, 5, 3, 2, 8, 9, 0, 1, 7, 6, 13, 12, 15, 14 };

bool decompiler::a64_printer_name ( void* context, uint64_t address, wchar_t* out, int32_t room ) {

	return static_cast < namer* > ( context )->name ( address, true, out, room );

}

int64_t decompiler::a64_expand_float ( int64_t imm8, uint8_t width ) {

	uint64_t sign = static_cast < uint64_t > ( imm8 >> 7 ) & 1;
	uint64_t high = static_cast < uint64_t > ( imm8 >> 6 ) & 1;
	uint64_t low = static_cast < uint64_t > ( imm8 >> 4 ) & 3;
	uint64_t fraction = static_cast < uint64_t > ( imm8 ) & 15;

	if ( width == 4 ) {

		uint64_t exponent = ( ( high ^ 1 ) << 7 ) | ( ( high ? 0x1Full : 0 ) << 2 ) | low;

		return static_cast < int64_t > ( ( sign << 31 ) | ( exponent << 23 ) | ( fraction << 19 ) );

	}

	uint64_t exponent = ( ( high ^ 1 ) << 10 ) | ( ( high ? 0xFFull : 0 ) << 2 ) | low;

	return static_cast < int64_t > ( ( sign << 63 ) | ( exponent << 52 ) | ( fraction << 48 ) );

}

int32_t decompiler::a64_bare ( const builder& k, int32_t e ) {

	while ( e >= 0 && k.exprs [ static_cast < size_t > ( e ) ].kind == op::CAST && !( k.exprs [ static_cast < size_t > ( e ) ].bits & FLOATING ) )
		e = k.exprs [ static_cast < size_t > ( e ) ].a;

	return e;

}

bool decompiler::a64_shifted_product ( const builder& k, int32_t e, int32_t& subject, int64_t& magic, int64_t& amount, uint8_t& bits ) {

	e = a64_bare ( k, e );

	if ( e < 0 || k.exprs [ static_cast < size_t > ( e ) ].kind != op::SHR )
		return false;

	const expr& shift = k.exprs [ static_cast < size_t > ( e ) ];

	if ( shift.a < 0 || shift.b < 0 || k.exprs [ static_cast < size_t > ( shift.b ) ].kind != op::CONST )
		return false;

	const expr& product = k.exprs [ static_cast < size_t > ( shift.a ) ];

	if ( product.kind != op::MUL || product.size != 8 || product.a < 0 || product.b < 0 )
		return false;

	int32_t constant = k.exprs [ static_cast < size_t > ( product.b ) ].kind == op::CONST ? product.b : ( k.exprs [ static_cast < size_t > ( product.a ) ].kind == op::CONST ? product.a : -1 );

	if ( constant < 0 )
		return false;

	int32_t value = constant == product.b ? product.a : product.b;
	const expr& widened = k.exprs [ static_cast < size_t > ( value ) ];

	if ( widened.kind != op::CAST || widened.size != 8 || widened.a < 0 || k.exprs [ static_cast < size_t > ( widened.a ) ].size != 4 )
		return false;

	subject = widened.a;
	magic = k.exprs [ static_cast < size_t > ( constant ) ].value;
	amount = k.exprs [ static_cast < size_t > ( shift.b ) ].value;
	bits = ( widened.bits & SIGNED ) ? SIGNED : UNSIGNED;

	return true;

}

bool decompiler::a64_unsigned_quotient ( uint64_t magic, int32_t shift, uint64_t divisor, bool added ) {

	if ( !divisor || divisor > 0xFFFFFFFFull || shift < 0 || shift > 63 )
		return false;

	uint64_t top = 0xFFFFFFFFull;
	uint64_t worst = top - ( top % divisor ) - 1;
	const uint64_t probes [ ] = { 0, 1, divisor - 1, divisor, divisor + 1, divisor * 2 - 1, 12345, 0x7FFFFFFFull, 0x80000000ull, top, worst, worst > divisor ? worst - divisor : 0 };

	for ( uint64_t x : probes ) {

		x &= top;

		uint64_t high = ( x * magic ) >> 32;
		uint64_t got = added ? ( ( high + ( ( x - high ) >> 1 ) ) >> shift ) : ( ( x * magic ) >> shift );

		if ( got != x / divisor )
			return false;

	}

	return true;

}

bool decompiler::a64_signed_quotient ( int64_t magic, int32_t shift, int64_t divisor ) {

	if ( divisor < 2 || divisor > 0x7FFFFFFF || shift < 32 || shift > 63 )
		return false;

	const int64_t probes [ ] = { 0, 1, -1, divisor, -divisor, divisor - 1, 1 - divisor, divisor + 1, -divisor - 1, 12345, -12345, 0x7FFFFFFF, -0x7FFFFFFF - 1, 0x7FFFFFFF - ( 0x7FFFFFFF % divisor ) - 1, -0x7FFFFFFF + ( 0x7FFFFFFF % divisor ) + 1 };

	for ( int64_t x : probes ) {

		int64_t got = ( ( x * magic ) >> shift ) + ( x < 0 ? 1 : 0 );

		if ( got != x / divisor )
			return false;

	}

	return true;

}

arm64::operand decompiler::a64_general_operand ( uint8_t reg, bool wide ) {

	arm64::operand item;

	item.type = arm64::kind::REG;
	item.size = wide ? arm64::bank::X : arm64::bank::W;
	item.reg = reg;

	return item;

}

int32_t decompiler::arm64_machine::reg_read ( const arm64::operand& item, uint8_t width ) {

	builder& k = *b;

	if ( a64_stack ( item ) )
		return k.make ( op::ADDRESS, 8, -1, -1, k.stack_var ( delta, 8 ), POINTER );

	if ( a64_zero ( item ) )
		return k.constant ( 0, width );

	int32_t slot = a64_slot ( item );

	if ( slot < 0 )
		return k.constant ( 0, width );

	if ( slot == 29 && frame && item.size == arm64::bank::X )
		return k.make ( op::ADDRESS, 8, -1, -1, k.stack_var ( frame_delta, 8 ), POINTER );

	int32_t value = family_value ( slot );

	if ( k.vector_family ( slot ) )
		return value;

	if ( k.exprs [ static_cast < size_t > ( value ) ].size > width )
		return k.cast ( value, width, 0 );

	return value;

}

int32_t decompiler::arm64_machine::modified ( const arm64::operand& item, int32_t value, uint8_t width ) {

	builder& k = *b;
	int32_t amount = item.amount;

	switch ( item.modifier ) {

		case arm64::shift::LSL:
			return amount ? k.binary ( op::SHL, value, k.constant ( amount, 1 ), width ) : value;

		case arm64::shift::LSR: {

			int32_t quotient = amount && width == 4 ? added_quotient ( value, amount ) : -1;

			if ( quotient >= 0 )
				return quotient;

			return amount ? k.binary ( op::SHR, value, k.constant ( amount, 1 ), width, UNSIGNED ) : value;

		}

		case arm64::shift::ASR: {

			int32_t half = amount == 1 ? halved ( value ) : -1;

			if ( half >= 0 )
				return half;

			return amount ? k.binary ( op::SHR, value, k.constant ( amount, 1 ), width, SIGNED ) : value;

		}

		case arm64::shift::ROR:
			return amount ? intrinsic ( I_ROTR, width, value, k.constant ( amount, 1 ) ) : value;

		case arm64::shift::UXTB:
		case arm64::shift::UXTH:
		case arm64::shift::UXTW:
		case arm64::shift::SXTB:
		case arm64::shift::SXTH:
		case arm64::shift::SXTW: {

			bool sign = item.modifier == arm64::shift::SXTB || item.modifier == arm64::shift::SXTH || item.modifier == arm64::shift::SXTW;
			uint8_t narrow = item.modifier == arm64::shift::UXTB || item.modifier == arm64::shift::SXTB ? 1 : ( item.modifier == arm64::shift::UXTH || item.modifier == arm64::shift::SXTH ? 2 : 4 );
			int32_t made = value;

			if ( narrow < width ) {

				if ( k.exprs [ static_cast < size_t > ( made ) ].size > narrow )
					made = k.cast ( made, narrow, 0 );

				made = k.cast ( made, width, sign ? SIGNED : UNSIGNED );

			}

			return amount ? k.binary ( op::MUL, made, k.constant ( 1ll << amount, width ), width ) : made;

		}

		case arm64::shift::UXTX:
		case arm64::shift::SXTX:
			return amount ? k.binary ( op::MUL, value, k.constant ( 1ll << amount, width ), width ) : value;

		default:
			return value;

	}

}

int32_t decompiler::arm64_machine::added_quotient ( int32_t value, int64_t amount ) {

	builder& k = *b;
	int32_t sum = a64_bare ( k, value );

	if ( sum < 0 || k.exprs [ static_cast < size_t > ( sum ) ].kind != op::ADD || k.exprs [ static_cast < size_t > ( sum ) ].size != 4 || amount < 0 || amount >= 32 )
		return -1;

	const expr joined = k.exprs [ static_cast < size_t > ( sum ) ];

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t high = side ? joined.b : joined.a;
		int32_t half = a64_bare ( k, side ? joined.a : joined.b );
		int32_t subject = -1;
		int64_t factor = 0;
		int64_t inner = 0;
		uint8_t sign = 0;

		if ( !a64_shifted_product ( k, high, subject, factor, inner, sign ) || inner != 32 || sign != UNSIGNED || half < 0 )
			continue;

		const expr& shifted = k.exprs [ static_cast < size_t > ( half ) ];

		if ( shifted.kind != op::SHR || shifted.b < 0 || k.exprs [ static_cast < size_t > ( shifted.b ) ].kind != op::CONST || k.exprs [ static_cast < size_t > ( shifted.b ) ].value != 1 || shifted.a < 0 )
			continue;

		const expr& difference = k.exprs [ static_cast < size_t > ( a64_bare ( k, shifted.a ) ) ];

		if ( difference.kind != op::SUB || !same_tree ( k, a64_bare ( k, difference.a ), a64_bare ( k, subject ), 0 ) || !same_tree ( k, a64_bare ( k, difference.b ), a64_bare ( k, high ), 0 ) )
			continue;

		double scale = 1.0;

		for ( int32_t i = 0; i < 33 + amount; i++ )
			scale *= 2.0;

		uint64_t divisor = static_cast < uint64_t > ( scale / ( 4294967296.0 + static_cast < double > ( static_cast < uint64_t > ( factor ) ) ) + 0.5 );

		if ( !a64_unsigned_quotient ( static_cast < uint64_t > ( factor ), static_cast < int32_t > ( amount ), divisor, true ) )
			continue;

		return k.make ( op::DIV, 4, subject, k.constant ( static_cast < int64_t > ( divisor ), 4 ), 0, UNSIGNED );

	}

	return -1;

}

int32_t decompiler::arm64_machine::halved ( int32_t value ) {

	builder& k = *b;
	int32_t sum = a64_bare ( k, value );

	if ( sum < 0 || k.exprs [ static_cast < size_t > ( sum ) ].kind != op::ADD )
		return -1;

	const expr joined = k.exprs [ static_cast < size_t > ( sum ) ];
	uint8_t size = joined.size;

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t whole = side ? joined.b : joined.a;
		int32_t top = a64_bare ( k, side ? joined.a : joined.b );

		if ( top < 0 || k.exprs [ static_cast < size_t > ( top ) ].kind != op::SHR || k.exprs [ static_cast < size_t > ( top ) ].b < 0 )
			continue;

		const expr& sign_bit = k.exprs [ static_cast < size_t > ( k.exprs [ static_cast < size_t > ( top ) ].b ) ];

		if ( sign_bit.kind != op::CONST || sign_bit.value != size * 8 - 1 || !same_tree ( k, a64_bare ( k, k.exprs [ static_cast < size_t > ( top ) ].a ), a64_bare ( k, whole ), 0 ) )
			continue;

		return k.make ( op::DIV, size, whole, k.constant ( 2, size ), 0, SIGNED );

	}

	return -1;

}

int32_t decompiler::arm64_machine::product_read ( const arm64::instruction& ins, int32_t index, uint8_t width ) {

	builder& k = *b;
	const arm64::operand& item = ins.operands [ index ];
	int32_t slot = a64_slot ( item );

	if ( item.type == arm64::kind::REG && item.size == arm64::bank::X && slot >= 0 && slot < 31 && regs [ slot ] >= 0 && item.modifier == arm64::shift::NONE ) {

		const expr& held = k.exprs [ static_cast < size_t > ( regs [ slot ] ) ];

		if ( held.kind == op::MUL && held.size == 8 && held.b >= 0 && k.exprs [ static_cast < size_t > ( held.b ) ].kind == op::CONST && held.a >= 0 && k.exprs [ static_cast < size_t > ( held.a ) ].kind == op::CAST )
			return regs [ slot ];

	}

	return source ( ins, index, width );

}

int32_t decompiler::arm64_machine::source ( const arm64::instruction& ins, int32_t index, uint8_t width ) {

	builder& k = *b;

	if ( index >= ins.count )
		return k.constant ( 0, width );

	const arm64::operand& item = ins.operands [ index ];

	switch ( item.type ) {

		case arm64::kind::REG: {

			int32_t value = reg_read ( item, a64_width ( item.size ) );

			return modified ( item, value, width );

		}

		case arm64::kind::IMM: {

			int64_t value = item.modifier == arm64::shift::LSL ? static_cast < int64_t > ( static_cast < uint64_t > ( item.value ) << item.amount ) : item.value;
			int32_t made = k.constant ( value, width );
			uint64_t raw = static_cast < uint64_t > ( value );

			if ( width == 8 && raw >= 0x10000 && k.file->section_at ( raw ) >= 0 )
				k.exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

			return made;

		}

		case arm64::kind::LABEL:
			return k.make ( op::CONST, 8, -1, -1, item.value, POINTER );

		default:
			return k.constant ( 0, width );

	}

}

int32_t decompiler::arm64_machine::fp_source ( const arm64::instruction& ins, int32_t index, uint8_t width ) {

	builder& k = *b;

	if ( index >= ins.count )
		return k.make ( op::REAL, width, -1, -1, 0, FLOATING );

	const arm64::operand& item = ins.operands [ index ];

	if ( item.type == arm64::kind::FLOAT )
		return k.make ( op::REAL, width, -1, -1, item.value < 0 ? 0 : a64_expand_float ( item.value, width ), FLOATING );

	if ( item.type != arm64::kind::REG )
		return k.make ( op::REAL, width, -1, -1, 0, FLOATING );

	if ( item.size == arm64::bank::X || item.size == arm64::bank::W )
		return reg_read ( item, a64_width ( item.size ) );

	int32_t value = family_value ( a64_slot ( item ) );
	const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

	if ( held.kind == op::CONST && held.value == 0 )
		return k.make ( op::REAL, width, -1, -1, 0, FLOATING );

	if ( held.kind == op::LOAD && held.size == 16 && width < 16 && held.a >= 0 )
		return k.make ( op::LOAD, width, held.a, -1, 0, FLOATING );

	return k.cast ( value, width, FLOATING );

}

void decompiler::arm64_machine::put ( const arm64::operand& item, int32_t value ) {

	builder& k = *b;

	if ( value < 0 || a64_stack ( item ) || a64_zero ( item ) )
		return;

	int32_t slot = a64_slot ( item );

	if ( slot < 0 )
		return;

	if ( item.type == arm64::kind::REG ) {

		uint8_t width = a64_width ( item.size );
		const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

		if ( held.size > width )
			value = k.cast ( value, width, static_cast < uint8_t > ( held.bits & FLOATING ) );

		if ( k.vector_family ( slot ) && !( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ) && k.exprs [ static_cast < size_t > ( value ) ].kind != op::CONST )
			value = k.make ( op::CAST, width, value, -1, 0, FLOATING | POINTER );

	}

	if ( slot == 29 && !( k.exprs [ static_cast < size_t > ( value ) ].kind == op::VAR && k.vars [ static_cast < size_t > ( k.exprs [ static_cast < size_t > ( value ) ].value ) ].family == 29 ) )
		frame = false;

	if ( k.vector_family ( slot ) && k.exprs [ static_cast < size_t > ( value ) ].size == 16 )
		k.vars [ static_cast < size_t > ( k.register_var ( slot ) ) ].size = 16;

	regs [ slot ] = value;
	reg_at [ slot ] = now;
	reads [ slot ] = 0;

	if ( k.exprs [ static_cast < size_t > ( value ) ].depth <= 12 )
		return;

	const expr chosen = k.exprs [ static_cast < size_t > ( value ) ];
	int32_t own = k.register_var ( slot );

	if ( chosen.kind != op::TERNARY || chosen.c < 0 || ( k.exprs [ static_cast < size_t > ( chosen.c ) ].kind == op::VAR && k.exprs [ static_cast < size_t > ( chosen.c ) ].value == own ) ) {

		materialize ( slot, 0 );

		return;

	}

	int32_t saved_a = guard_a;
	int32_t saved_b = guard_b;

	guard_a = chosen.a;
	guard_b = chosen.b;
	regs [ slot ] = chosen.c;
	materialize ( slot, 0 );

	int32_t old = ( chosen.bits & FLOATING ) ? k.cast ( k.var_expr ( own, 0 ), chosen.size, FLOATING ) : k.var_expr ( own, chosen.size );
	int32_t split = k.make ( op::TERNARY, chosen.size, guard_a, guard_b, 0, chosen.bits );

	guard_a = saved_a;
	guard_b = saved_b;
	k.exprs [ static_cast < size_t > ( split ) ].c = old;
	k.deepen ( split );
	regs [ slot ] = split;
	reg_at [ slot ] = now;
	materialize ( slot, 0 );

}

bool decompiler::arm64_machine::stack_of ( uint8_t reg, int64_t& offset ) {

	builder& k = *b;

	if ( reg == 31 ) {

		offset = delta;

		return true;

	}

	if ( reg == 29 && frame ) {

		offset = frame_delta;

		return true;

	}

	if ( reg > 30 || regs [ reg ] < 0 )
		return false;

	const expr& value = k.exprs [ static_cast < size_t > ( regs [ reg ] ) ];

	if ( value.kind == op::ADDRESS && value.a < 0 && value.value >= 0 && k.vars [ static_cast < size_t > ( value.value ) ].kind != var_kind::REGISTER ) {

		offset = k.vars [ static_cast < size_t > ( value.value ) ].offset;

		return true;

	}

	if ( value.kind == op::ADD && value.a >= 0 && value.b >= 0 && k.exprs [ static_cast < size_t > ( value.b ) ].kind == op::CONST ) {

		const expr& inner = k.exprs [ static_cast < size_t > ( value.a ) ];

		if ( inner.kind == op::ADDRESS && inner.a < 0 && inner.value >= 0 && k.vars [ static_cast < size_t > ( inner.value ) ].kind != var_kind::REGISTER ) {

			offset = k.vars [ static_cast < size_t > ( inner.value ) ].offset + k.exprs [ static_cast < size_t > ( value.b ) ].value;

			return true;

		}

	}

	return false;

}

decompiler::a64_place decompiler::arm64_machine::place ( const arm64::instruction& ins, const arm64::operand& m, int64_t extra ) {

	builder& k = *b;
	a64_place out;

	if ( m.type == arm64::kind::LABEL ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( m.value + extra );

		return out;

	}

	int64_t offset = ( m.mode == arm64::addressing::POST || m.mode == arm64::addressing::POST_REGISTER ? 0 : m.value ) + extra;
	int64_t base_offset = 0;

	if ( m.mode == arm64::addressing::REGISTER ) {

		arm64::operand index = a64_general_operand ( m.index, m.index_size == arm64::bank::X );

		index.modifier = m.modifier;
		index.amount = m.amount;

		int32_t scaled = modified ( index, reg_read ( index, m.index_size == arm64::bank::X ? 8 : 4 ), 8 );
		int32_t base = -1;

		if ( m.modifier == arm64::shift::LSL && m.amount ) {

			int32_t plain = reg_read ( index, 8 );

			scaled = k.binary ( op::MUL, plain, k.constant ( 1ll << m.amount, 8 ), 8 );

		}

		if ( stack_of ( m.reg, base_offset ) )
			base = k.make ( op::ADDRESS, 8, -1, -1, k.stack_var ( base_offset + offset, unsized_addresses ? 0 : 8 ), POINTER );
		else {

			base = reg_read ( a64_general_operand ( m.reg, true ), 8 );

			if ( offset )
				base = k.binary ( op::ADD, base, k.constant ( offset, 8 ), 8 );

		}

		out.address = k.binary ( op::ADD, base, scaled, 8 );

		return out;

	}

	if ( stack_of ( m.reg, base_offset ) ) {

		out.stack = true;
		out.slot = base_offset + offset;

		return out;

	}

	int32_t base = reg_read ( a64_general_operand ( m.reg, true ), 8 );
	const expr& known = k.exprs [ static_cast < size_t > ( base ) ];

	if ( known.kind == op::GLOBAL && known.size == 8 && !offset && k.file ) {

		for ( const loader::import& item : k.file->imports ) {

			if ( item.slot != static_cast < uint64_t > ( known.value ) || k.file->type == loader::format::PE64 || k.file->type == loader::format::PE32 )
				continue;

			out.absolute = true;
			out.target = item.slot;

			return out;

		}

	}

	if ( known.kind == op::CONST && ( ( known.bits & POINTER ) || k.file->section_at ( static_cast < uint64_t > ( known.value + offset ) ) >= 0 ) ) {

		out.absolute = true;
		out.target = static_cast < uint64_t > ( known.value + offset );

		return out;

	}

	out.address = offset ? k.binary ( op::ADD, base, k.constant ( offset, 8 ), 8 ) : base;

	return out;

}

bool decompiler::arm64_machine::guard_slot ( uint64_t address ) const {

	wchar_t name [ 200 ];

	if ( cookie_global && address == cookie_global )
		return true;

	if ( !b->names || !b->names->name ( address, false, name, 200 ) )
		return false;

	return base::same_text ( name, L"__stack_chk_guard" ) || base::same_text ( name, L"__security_cookie" ) || base::same_text ( name, L"__stack_chk_guard@@GLIBC_2.17" );

}

int32_t decompiler::arm64_machine::fetch ( const a64_place& where, uint8_t size, uint8_t bits ) {

	builder& k = *b;

	if ( where.stack ) {

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot )
				return k.var_expr ( k.register_var ( k.saved_families [ static_cast < size_t > ( i ) ] ), size );

		}

		int32_t index = k.stack_var ( where.slot, size );

		if ( k.vars [ static_cast < size_t > ( index ) ].kind == var_kind::PARAMETER )
			k.vars [ static_cast < size_t > ( index ) ].bits |= bits & FLOATING;

		int32_t made = k.var_expr ( index, size );

		if ( ( bits & FLOATING ) && !( k.exprs [ static_cast < size_t > ( made ) ].bits & FLOATING ) )
			made = k.make ( op::CAST, size, made, -1, 0, FLOATING | POINTER );

		return made;

	}

	if ( where.absolute ) {

		int64_t known = 0;

		if ( !( bits & FLOATING ) && read_only_value ( where.target, size, known ) )
			return k.constant ( known, size );

		if ( bits & FLOATING )
			k.float_globals.push ( where.target );

		return k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), bits & FLOATING );

	}

	note_field ( where.address, size, bits & FLOATING );

	return k.make ( op::LOAD, size, where.address, -1, 0, bits & FLOATING );

}

int32_t decompiler::arm64_machine::stored ( const arm64::operand& item, uint8_t size ) {

	builder& k = *b;

	if ( item.size == arm64::bank::X || item.size == arm64::bank::W ) {

		int32_t value = reg_read ( item, a64_width ( item.size ) );

		if ( k.exprs [ static_cast < size_t > ( value ) ].size > size )
			value = k.cast ( value, size, 0 );

		return value;

	}

	int32_t value = family_value ( a64_slot ( item ) );

	if ( size < 16 && k.exprs [ static_cast < size_t > ( value ) ].size != size )
		value = k.cast ( value, size, FLOATING );

	return value;

}

void decompiler::arm64_machine::deposit ( const arm64::instruction& ins, const arm64::operand& m, int64_t extra, uint8_t size, const arm64::operand& from ) {

	builder& k = *b;
	uint64_t at = ins.address;
	a64_place probe = place ( ins, m, extra );

	if ( probe.absolute )
		flush ( wide_live, 1, static_cast < int64_t > ( probe.target ), size );
	else if ( probe.stack )
		flush ( wide_live, outgoing_args && probe.slot - delta >= 0 && probe.slot - delta < 64 ? 3 : 2, probe.slot, size );
	else
		flush ( wide_live );

	a64_place where = probe.stack || probe.absolute ? probe : place ( ins, m, extra );
	int32_t value = stored ( from, size );

	for ( int32_t s = 0; s < machine_slots; s++ ) {

		if ( regs [ s ] != value || !( wide_live & ( 1ull << s ) ) )
			continue;

		const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

		if ( held.kind != op::VAR && held.kind != op::CONST && held.depth >= 3 ) {

			uint8_t width = held.size;

			materialize ( s, at );
			value = k.var_expr ( k.register_var ( s ), width );

		}

		break;

	}

	if ( where.stack ) {

		const expr incoming = k.exprs [ static_cast < size_t > ( value ) ];

		if ( incoming.kind == op::VAR ) {

			const variable& origin = k.vars [ static_cast < size_t > ( incoming.value ) ];

			if ( origin.kind == var_kind::REGISTER && origin.family >= 0 && !origin.assigned && k.saved_family ( origin.family ) ) {

				k.saved_offsets.push ( where.slot );
				k.saved_families.push ( origin.family );

				return;

			}

		}

		for ( int32_t i = 0; i < k.saved_offsets.count ( ); i++ ) {

			if ( k.saved_offsets [ static_cast < size_t > ( i ) ] == where.slot ) {

				k.saved_offsets.remove_at ( static_cast < size_t > ( i ) );
				k.saved_families.remove_at ( static_cast < size_t > ( i ) );

				break;

			}

		}

		int32_t index = k.stack_var ( where.slot, size );
		const expr stored = k.exprs [ static_cast < size_t > ( value ) ];
		bool guarded = stored.kind == op::GLOBAL && guard_slot ( static_cast < uint64_t > ( stored.value ) );

		if ( stored.kind == op::XOR && stored.a >= 0 && stored.b >= 0 ) {

			const expr& left = k.exprs [ static_cast < size_t > ( stored.a ) ];
			const expr& right = k.exprs [ static_cast < size_t > ( stored.b ) ];

			guarded = ( left.kind == op::GLOBAL && right.kind == op::ADDRESS ) || ( right.kind == op::GLOBAL && left.kind == op::ADDRESS );

		}

		if ( stored.kind == op::LOAD && stored.a >= 0 ) {

			const expr& where_read = k.exprs [ static_cast < size_t > ( stored.a ) ];

			if ( where_read.kind == op::ADD && where_read.a >= 0 && where_read.b >= 0 && k.exprs [ static_cast < size_t > ( where_read.b ) ].kind == op::CONST && k.exprs [ static_cast < size_t > ( where_read.b ) ].value == 0x28 && tls_value ( where_read.a ) )
				guarded = true;

		}

		if ( guarded && k.vars [ static_cast < size_t > ( index ) ].kind == var_kind::STACK ) {

			k.vars [ static_cast < size_t > ( index ) ].cookie = true;

			return;

		}

		protect ( index, -1, at );

		variable& item = k.vars [ static_cast < size_t > ( index ) ];

		if ( stored.bits & FLOATING )
			item.bits |= FLOATING;

		int32_t made = emit ( stmt::ASSIGN, k.make ( op::VAR, item.size, -1, -1, index ), value, at );

		if ( size == 8 && ( stored.kind == op::GLOBAL || ( stored.kind == op::LOAD && stored.a >= 0 && ( k.exprs [ static_cast < size_t > ( stored.a ) ].kind == op::GLOBAL || k.exprs [ static_cast < size_t > ( stored.a ) ].kind == op::CONST ) ) ) ) {

			guard_vars.push ( index );
			guard_stmts.push ( made );
			guard_values.push ( value );

		}
		int64_t relative = where.slot - delta;

		if ( relative >= 0 && relative < 8 * 16 && ( relative & 7 ) == 0 ) {

			stack_args [ relative / 8 ] = value;
			stack_stmt [ relative / 8 ] = made;

		}

		return;

	}

	if ( where.absolute ) {

		if ( k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING )
			k.float_globals.push ( where.target );

		emit ( stmt::ASSIGN, k.make ( op::GLOBAL, size, -1, -1, static_cast < int64_t > ( where.target ), k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ), value, at );

		return;

	}

	if ( flag_kind && k.contains_load ( flag_a ) )
		flag_a = spill ( flag_a, at );

	if ( flag_kind && k.contains_load ( flag_b ) )
		flag_b = spill ( flag_b, at );

	if ( flag_kind && flag_c >= 0 && k.contains_load ( flag_c ) )
		flag_c = spill ( flag_c, at );

	note_field ( where.address, size, k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING );
	emit ( stmt::STORE, k.make ( op::LOAD, size, where.address, -1, 0, k.exprs [ static_cast < size_t > ( value ) ].bits & FLOATING ), value, at );

}

void decompiler::arm64_machine::writeback ( const arm64::operand& m ) {

	builder& k = *b;

	if ( m.type != arm64::kind::MEM || ( m.mode != arm64::addressing::PRE && m.mode != arm64::addressing::POST && m.mode != arm64::addressing::POST_REGISTER ) )
		return;

	if ( m.reg == 31 ) {

		if ( m.mode != arm64::addressing::POST_REGISTER )
			delta += m.value;

		return;

	}

	arm64::operand base = a64_general_operand ( m.reg, true );
	int32_t step_value = m.mode == arm64::addressing::POST_REGISTER ? reg_read ( a64_general_operand ( m.index, true ), 8 ) : k.constant ( m.value, 8 );
	int64_t offset = 0;

	if ( m.mode != arm64::addressing::POST_REGISTER && stack_of ( m.reg, offset ) && !( m.reg == 29 && frame ) ) {

		put ( base, k.make ( op::ADDRESS, 8, -1, -1, k.stack_var ( offset + m.value, unsized_addresses ? 0 : 8 ), POINTER ) );

		return;

	}

	put ( base, k.binary ( op::ADD, reg_read ( base, 8 ), step_value, 8 ) );

}

bool decompiler::arm64_machine::nzcv_holds ( uint8_t nzcv, int32_t cond ) const {

	bool n = ( nzcv & 8 ) != 0;
	bool z = ( nzcv & 4 ) != 0;
	bool c = ( nzcv & 2 ) != 0;
	bool v = ( nzcv & 1 ) != 0;

	switch ( cond ) {

		case 0: return z;
		case 1: return !z;
		case 2: return c;
		case 3: return !c;
		case 4: return n;
		case 5: return !n;
		case 6: return v;
		case 7: return !v;
		case 8: return c && !z;
		case 9: return !( c && !z );
		case 10: return n == v;
		case 11: return n != v;
		case 12: return !z && n == v;
		case 13: return !( !z && n == v );
		default: return true;

	}

}

int32_t decompiler::arm64_machine::float_test ( int32_t cond ) {

	builder& k = *b;
	int32_t a = flag_a;
	int32_t c = flag_b;
	uint8_t size = flag_size;

	switch ( cond ) {

		case 0:
			return k.binary ( op::EQ, a, c, size, FLOATING );

		case 1:
			return k.binary ( op::NE, a, c, size, FLOATING );

		case 3:
		case 4:
		case 11:
			return k.binary ( op::LT, a, c, size, FLOATING );

		case 2:
		case 5:
		case 10:
			return k.binary ( op::GE, a, c, size, FLOATING );

		case 8:
		case 12:
			return k.binary ( op::GT, a, c, size, FLOATING );

		case 9:
		case 13:
			return k.binary ( op::LE, a, c, size, FLOATING );

		case 6:
		case 7: {

			int32_t made = intrinsic ( I_UNORDERED, 1, a, c );

			return cond == 6 ? made : k.negate ( made );

		}

		default:
			return k.constant ( 1, 1 );

	}

}

int32_t decompiler::arm64_machine::test ( int32_t cond ) {

	builder& k = *b;

	if ( cond < 0 || cond >= 14 )
		return k.constant ( 1, 1 );

	if ( flag_kind && flag_c >= 0 ) {

		int32_t chain = flag_c;
		uint8_t nzcv = flag_nzcv;

		flag_c = -1;

		int32_t inner = test ( cond );

		flag_c = chain;

		if ( nzcv_holds ( nzcv, cond ) )
			return k.make ( op::LOR, 1, k.negate ( chain ), inner );

		return k.make ( op::LAND, 1, chain, inner );

	}

	if ( flag_kind == 4 )
		return float_test ( cond );

	if ( flag_kind == 2 && ( cond == 2 || cond == 3 || cond == 8 || cond == 9 ) )
		return cond == 2 || cond == 8 ? k.constant ( 0, 1 ) : ( cond == 3 ? k.constant ( 1, 1 ) : condition ( 6 ) );

	return condition ( a64_x86_codes [ cond ] );

}

int32_t decompiler::arm64_machine::cookie_test ( int32_t cond ) {

	builder& k = *b;

	if ( flag_kind != 1 || flag_a < 0 || flag_b < 0 || ( cond != 0 && cond != 1 ) )
		return -1;

	auto cookie = [ & ] ( int32_t e ) {

		while ( e >= 0 && k.exprs [ static_cast < size_t > ( e ) ].kind == op::CAST )
			e = k.exprs [ static_cast < size_t > ( e ) ].a;

		return e >= 0 && k.exprs [ static_cast < size_t > ( e ) ].kind == op::VAR && k.vars [ static_cast < size_t > ( k.exprs [ static_cast < size_t > ( e ) ].value ) ].cookie;

	};

	auto guard = [ & ] ( int32_t e ) {

		while ( e >= 0 && k.exprs [ static_cast < size_t > ( e ) ].kind == op::CAST )
			e = k.exprs [ static_cast < size_t > ( e ) ].a;

		if ( e < 0 )
			return false;

		const expr& node = k.exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind == op::GLOBAL )
			return guard_slot ( static_cast < uint64_t > ( node.value ) );

		return node.kind == op::LOAD && node.a >= 0 && k.exprs [ static_cast < size_t > ( node.a ) ].kind == op::ADD && k.exprs [ static_cast < size_t > ( node.a ) ].a >= 0 && k.exprs [ static_cast < size_t > ( node.a ) ].b >= 0 && k.exprs [ static_cast < size_t > ( k.exprs [ static_cast < size_t > ( node.a ) ].b ) ].kind == op::CONST && k.exprs [ static_cast < size_t > ( k.exprs [ static_cast < size_t > ( node.a ) ].b ) ].value == 0x28 && tls_value ( k.exprs [ static_cast < size_t > ( node.a ) ].a );

	};

	if ( ( cookie ( flag_a ) && guard ( flag_b ) ) || ( cookie ( flag_b ) && guard ( flag_a ) ) )
		return k.constant ( cond == 0 ? 1 : 0, 1 );

	for ( int32_t side = 0; side < 2 && fail_dies; side++ ) {

		int32_t mine = a64_bare ( k, side ? flag_b : flag_a );
		int32_t other = a64_bare ( k, side ? flag_a : flag_b );

		if ( mine < 0 || other < 0 || k.exprs [ static_cast < size_t > ( mine ) ].kind != op::VAR )
			continue;

		int32_t v = static_cast < int32_t > ( k.exprs [ static_cast < size_t > ( mine ) ].value );

		for ( int32_t i = 0; i < guard_vars.count ( ); i++ ) {

			if ( guard_vars [ static_cast < size_t > ( i ) ] != v || k.vars [ static_cast < size_t > ( v ) ].kind != var_kind::STACK || !same_tree ( k, other, a64_bare ( k, guard_values [ static_cast < size_t > ( i ) ] ), 0 ) )
				continue;

			k.vars [ static_cast < size_t > ( v ) ].cookie = true;
			k.statements [ static_cast < size_t > ( guard_stmts [ static_cast < size_t > ( i ) ] ) ].kind = stmt::NOP;

			return k.constant ( cond == 0 ? 1 : 0, 1 );

		}

	}

	return -1;

}

bool decompiler::arm64_machine::tls_value ( int32_t e ) const {

	const builder& k = *b;

	e = a64_bare ( k, e );

	if ( e < 0 )
		return false;

	auto thread_base = [ & ] ( int32_t x ) {

		const expr& node = k.exprs [ static_cast < size_t > ( x ) ];

		return node.kind == op::INTRINSIC && node.value == I_READ_STATUS && node.arg_count == 1 && k.exprs [ static_cast < size_t > ( k.args [ static_cast < size_t > ( node.first_arg ) ] ) ].value == 0xDE82;

	};

	if ( thread_base ( e ) )
		return true;

	const expr& node = k.exprs [ static_cast < size_t > ( e ) ];

	if ( node.kind != op::VAR )
		return false;

	for ( int32_t s = k.statements.count ( ) - 1; s >= 0; s-- ) {

		const statement& line = k.statements [ static_cast < size_t > ( s ) ];

		if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 || k.exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR || k.exprs [ static_cast < size_t > ( line.left ) ].value != node.value )
			continue;

		return thread_base ( line.right );

	}

	return false;

}

bool decompiler::arm64_machine::guard_call ( int32_t made, uint64_t direct ) {

	builder& k = *b;
	const expr& item = k.exprs [ static_cast < size_t > ( made ) ];
	wchar_t name [ 200 ];
	bool checker = direct && ( direct == cookie_check || ( k.names && k.names->name ( direct, true, name, 200 ) && base::same_text ( name, L"__security_check_cookie" ) ) );

	if ( !checker || item.arg_count < 1 )
		return false;

	auto marked = [ & ] ( int32_t e ) {

		e = a64_bare ( k, e );

		return e >= 0 && k.exprs [ static_cast < size_t > ( e ) ].kind == op::VAR && k.vars [ static_cast < size_t > ( k.exprs [ static_cast < size_t > ( e ) ].value ) ].cookie;

	};

	int32_t passed = a64_bare ( k, k.args [ static_cast < size_t > ( item.first_arg ) ] );

	if ( marked ( passed ) )
		return true;

	const expr& mixed = k.exprs [ static_cast < size_t > ( passed ) ];

	return mixed.kind == op::XOR && ( marked ( mixed.a ) || marked ( mixed.b ) );

}

int32_t decompiler::arm64_machine::compare_value ( int32_t value, uint8_t size ) {

	builder& k = *b;
	const expr& node = k.exprs [ static_cast < size_t > ( value ) ];

	if ( node.kind == op::CONST )
		return k.constant ( -node.value, size );

	return k.make ( op::NEG, size, value );

}

void decompiler::arm64_machine::forget_calls ( ) {

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( a64_clobbered & ( 1ull << slot ) )
			regs [ slot ] = -1;

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		stack_args [ i ] = -1;
		stack_stmt [ i ] = -1;

	}

}

int32_t decompiler::arm64_machine::call ( const arm64::instruction& ins, uint64_t target_address ) {

	builder& k = *b;
	int32_t target = -1;
	uint64_t direct = target_address;

	call_void = false;
	call_float = false;

	if ( !direct && ins.count && ins.operands [ 0 ].type == arm64::kind::REG ) {

		call_mask &= ~a64_bit ( a64_slot ( ins.operands [ 0 ] ) );
		target = reg_read ( ins.operands [ 0 ], 8 );

		const expr& held = k.exprs [ static_cast < size_t > ( target ) ];

		if ( held.kind == op::GLOBAL || ( held.kind == op::CONST && ( held.bits & POINTER ) ) ) {

			direct = static_cast < uint64_t > ( held.value );
			target = -1;

		} else if ( held.kind == op::VAR && k.vars [ static_cast < size_t > ( held.value ) ].kind == var_kind::REGISTER ) {

			int32_t writes = 0;
			uint64_t slot = 0;

			for ( const statement& line : k.statements ) {

				if ( line.kind != stmt::ASSIGN || line.left < 0 || k.exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR || k.exprs [ static_cast < size_t > ( line.left ) ].value != held.value )
					continue;

				writes++;

				const expr& from = k.exprs [ static_cast < size_t > ( line.right ) ];

				slot = from.kind == op::GLOBAL ? static_cast < uint64_t > ( from.value ) : 0;

			}

			for ( const loader::import& item : k.file->imports ) {

				if ( writes == 1 && slot && item.slot == slot ) {

					direct = slot;
					target = -1;

					break;

				}

			}

		}

	}

	if ( direct && k.db->function_starting ( direct ) < 0 ) {

		uint64_t slot = arm64_stub_slot ( *k.db, direct );

		if ( slot )
			direct = slot;

	}

	wchar_t name [ 200 ];
	const wchar_t* declared = direct ? k.names->prototype ( direct ) : nullptr;
	int32_t callee = direct ? k.db->function_starting ( direct ) : -1;
	int32_t count = -1;

	if ( !declared && direct && k.names->name ( direct, true, name, 200 ) ) {

		declared = api_prototype ( name );
		count = import_arguments ( name );

	}

	if ( !declared && callee >= 0 && ( k.db->functions [ static_cast < size_t > ( callee ) ].flags & analysis::THUNK ) && k.db->functions [ static_cast < size_t > ( callee ) ].import >= 0 ) {

		const wchar_t* imported = k.file->imports [ static_cast < size_t > ( k.db->functions [ static_cast < size_t > ( callee ) ].import ) ].name.get ( );

		declared = api_prototype ( imported );

		if ( count < 0 )
			count = import_arguments ( imported );

	}

	c_prototype* shape = nullptr;

	if ( declared ) {

		shape = new c_prototype ( );

		base::writer problem;

		if ( !parse_prototype ( declared, true, *shape, problem ) ) {

			delete shape;
			shape = nullptr;

		}

	}

	uint8_t result_size = 8;
	uint8_t result_bits = 0;

	if ( shape ) {

		call_void = shape->result_type.empty && !shape->result_type.pointer;

		if ( shape->result_type.bits & FLOATING )
			call_float = true;
		else if ( !shape->result_type.pointer && !shape->result_type.empty && shape->result_type.size > 0 && shape->result_type.size < result_size ) {

			result_size = shape->result_type.size;
			result_bits = shape->result_type.bits & ( SIGNED | UNSIGNED );

		}

	}

	int32_t made = k.make ( op::CALL, result_size, target, -1, static_cast < int64_t > ( direct ), result_bits );
	int32_t first = k.args.count ( );
	base::list < int32_t > list;
	int32_t integers = -1;
	int32_t floats = -1;

	for ( int32_t p = 0; p < 8; p++ ) {

		if ( call_mask & ( 1ull << p ) )
			integers = p;

		if ( call_mask & ( 1ull << ( 32 + p ) ) )
			floats = p;

	}

	auto integer_arg = [ & ] ( int32_t p ) {

		return family_value ( p );

	};

	auto float_arg = [ & ] ( int32_t p ) {

		return regs [ 32 + p ] >= 0 ? regs [ 32 + p ] : family_value ( 32 + p );

	};

	auto stacked = [ & ] ( int32_t from, int32_t limit ) {

		for ( int32_t i = from; i < 16 && i < limit && stack_args [ i ] >= 0; i++ ) {

			list.push ( stack_args [ i ] );

			if ( stack_stmt [ i ] >= 0 )
				k.statements [ static_cast < size_t > ( stack_stmt [ i ] ) ].kind = stmt::NOP;

		}

	};

	if ( shape ) {

		int32_t next_integer = 0;
		int32_t next_float = 0;
		int32_t spilled = 0;

		for ( int32_t p = 0; p < shape->count; p++ ) {

			bool real = ( shape->params [ p ].bits & FLOATING ) && !shape->params [ p ].pointer;

			if ( real && next_float < 8 )
				list.push ( float_arg ( next_float++ ) );
			else if ( !real && next_integer < 8 )
				list.push ( integer_arg ( next_integer++ ) );
			else if ( spilled < 16 && stack_args [ spilled ] >= 0 ) {

				list.push ( stack_args [ spilled ] );

				if ( stack_stmt [ spilled ] >= 0 )
					k.statements [ static_cast < size_t > ( stack_stmt [ spilled ] ) ].kind = stmt::NOP;

				spilled++;

			} else
				list.push ( k.constant ( 0, 8 ) );

		}

		uint8_t kinds [ 32 ];
		int32_t listed = -1;

		if ( shape->variadic && shape->count > 0 && !list.empty ( ) ) {

			const expr& text = k.exprs [ static_cast < size_t > ( list.back ( ) ) ];

			if ( ( text.kind == op::CONST && ( text.bits & POINTER ) ) || text.kind == op::TEXT )
				listed = arm64_format_kinds ( *k.file, static_cast < uint64_t > ( text.value ), kinds, 32 );

		}

		if ( shape->variadic && k.file && ( k.file->type == loader::format::MACHO64 || k.file->type == loader::format::MACHO32 ) )
			stacked ( spilled, listed >= 0 ? spilled + listed : 16 );
		else if ( shape->variadic && listed >= 0 ) {

			for ( int32_t i = 0; i < listed; i++ ) {

				if ( kinds [ i ] && next_float < 8 )
					list.push ( float_arg ( next_float++ ) );
				else if ( !kinds [ i ] && next_integer < 8 )
					list.push ( integer_arg ( next_integer++ ) );
				else if ( spilled < 16 && stack_args [ spilled ] >= 0 ) {

					list.push ( stack_args [ spilled ] );

					if ( stack_stmt [ spilled ] >= 0 )
						k.statements [ static_cast < size_t > ( stack_stmt [ spilled ] ) ].kind = stmt::NOP;

					spilled++;

				}

			}

		} else if ( shape->variadic ) {

			for ( int32_t p = next_integer; p <= integers; p++ )
				list.push ( integer_arg ( p ) );

			for ( int32_t p = next_float; p <= floats; p++ )
				list.push ( float_arg ( p ) );

			if ( integers == 7 )
				stacked ( spilled, 16 );

		}

	} else {

		if ( call_mask & ( 1ull << 8 ) )
			list.push ( integer_arg ( 8 ) );

		for ( int32_t p = 0; p <= integers; p++ )
			list.push ( integer_arg ( p ) );

		for ( int32_t p = 0; p <= floats; p++ )
			list.push ( float_arg ( p ) );

		if ( ( integers == 7 || floats == 7 ) && ( count < 0 || count > 8 ) )
			stacked ( 0, count < 0 ? 16 : count - 8 );

	}

	delete shape;

	for ( int32_t value : list )
		k.args.push ( value );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = first;
	k.exprs [ static_cast < size_t > ( made ) ].arg_count = list.count ( );

	for ( int32_t value : list )
		k.exprs [ static_cast < size_t > ( made ) ].depth = base::max ( k.exprs [ static_cast < size_t > ( made ) ].depth, k.exprs [ static_cast < size_t > ( value ) ].depth + 1 );

	if ( target >= 0 )
		k.exprs [ static_cast < size_t > ( made ) ].depth = base::max ( k.exprs [ static_cast < size_t > ( made ) ].depth, k.exprs [ static_cast < size_t > ( target ) ].depth + 1 );

	return made;

}

void decompiler::arm64_machine::finish_call ( const arm64::instruction& ins, int32_t made ) {

	builder& k = *b;

	if ( call_void ) {

		emit ( stmt::EXPR, -1, made, ins.address );

		return;

	}

	bool integer = ( wide_live & 1ull ) != 0;
	bool real = ( wide_live & ( 1ull << 32 ) ) != 0;
	uint64_t direct = static_cast < uint64_t > ( k.exprs [ static_cast < size_t > ( made ) ].value );
	int32_t width = 0;
	int32_t parts = 1;
	bool floating = real && ( call_float || !integer );

	if ( direct && k.db->function_starting ( direct ) >= 0 && ( floating ? ( wide_live & ( 1ull << 33 ) ) : ( integer && ( wide_live & 2ull ) ) ) )
		parts = arm64_result_registers ( *k.db, direct, floating, width );

	if ( parts > 1 ) {

		variable& holder = k.vars.emplace ( );
		int32_t tuple = k.vars.count ( ) - 1;
		wchar_t text [ 48 ];
		bool lanes = ( width & 0x100 ) != 0;

		width &= 0xFF;

		int32_t shape = lanes ? ( width == 16 ? 5 : 4 ) : ( width == 8 ? 6 : ( width == 2 ? 2 : 4 ) );

		holder.kind = var_kind::REGISTER;
		holder.size = 16;
		holder.bits = static_cast < uint8_t > ( floating ? FLOATING : 0 );

		if ( k.var_types.count ( ) < k.vars.count ( ) )
			k.var_types.resize ( k.vars.size ( ) );

		if ( !floating )
			k.var_types [ static_cast < size_t > ( tuple ) ].set ( L"__int128" );
		else if ( lanes ) {

			a64_code_text ( a64_code ( 2, shape, parts ), text, 48 );
			k.var_types [ static_cast < size_t > ( tuple ) ].set ( text );

		} else {

			a64_hfa_name ( width, parts, text, 48 );
			k.var_types [ static_cast < size_t > ( tuple ) ].set ( text );

		}

		k.exprs [ static_cast < size_t > ( made ) ].size = 16;
		k.exprs [ static_cast < size_t > ( made ) ].bits = static_cast < uint8_t > ( floating ? FLOATING : 0 );
		emit ( stmt::ASSIGN, k.var_expr ( tuple, 16 ), made, ins.address );

		for ( int32_t i = 0; i < parts; i++ ) {

			int32_t slot = floating ? 32 + i : i;
			int32_t list [ 2 ] = { k.var_expr ( tuple, 16 ), k.constant ( i, 4 ) };

			if ( !floating )
				regs [ slot ] = i ? a64_intrinsic ( k, a64_memory_id ( a64_op_high, 1, 0, 0 ), 8, list, 1 ) : k.cast ( list [ 0 ], 8, 0 );
			else
				regs [ slot ] = a64_intrinsic ( k, a64_memory_id ( lanes ? a64_op_member : a64_op_field, parts, 2, shape ), static_cast < uint8_t > ( width ), list, 2 );

			if ( !floating && i )
				k.exprs [ static_cast < size_t > ( regs [ slot ] ) ].bits = 0;

			reg_at [ slot ] = now;

		}

		return;

	}

	if ( real && ( call_float || !integer ) ) {

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;
		regs [ 32 ] = made;
		reg_at [ 32 ] = now;
		materialize ( 32, ins.address );

	} else if ( integer ) {

		regs [ 0 ] = made;
		reg_at [ 0 ] = now;
		materialize ( 0, ins.address );

	} else
		emit ( stmt::EXPR, -1, made, ins.address );

}

int32_t decompiler::arm64_machine::place_address ( const a64_place& where ) {

	builder& k = *b;

	if ( where.stack )
		return k.make ( op::ADDRESS, 8, -1, -1, k.stack_var ( where.slot, unsized_addresses ? 0 : 8 ), POINTER );

	if ( where.absolute )
		return k.make ( op::CONST, 8, -1, -1, static_cast < int64_t > ( where.target ), POINTER );

	return where.address;

}

int32_t decompiler::arm64_machine::lane_shape ( const arm64::operand& list ) {

	builder& k = *b;
	int32_t bytes = list.size == arm64::bank::B ? 1 : ( list.size == arm64::bank::H ? 2 : ( list.size == arm64::bank::S ? 4 : 8 ) );
	int32_t slot = 32 + ( list.reg & 31 );
	bool q = ( list.lane + 1 ) * bytes > 8;

	if ( !q ) {

		int32_t held = regs [ slot ];

		q = !( held >= 0 && k.exprs [ static_cast < size_t > ( held ) ].size == 8 );

	}

	return a64_element_shape ( list.size, q );

}

int32_t decompiler::arm64_machine::lane_pack ( const arm64::operand& list, int32_t count, int32_t shape ) {

	builder& k = *b;
	int32_t parts [ 4 ] = { -1, -1, -1, -1 };
	int32_t tuple = -1;
	bool whole = true;

	for ( int32_t i = 0; i < count; i++ ) {

		parts [ i ] = family_value ( 32 + ( ( list.reg + i ) & 31 ) );

		const expr& part = k.exprs [ static_cast < size_t > ( parts [ i ] ) ];
		int32_t op = 0;
		int32_t n = 0;
		int32_t flavor = 0;
		int32_t form = 0;

		if ( !whole || part.kind != op::INTRINSIC || part.arg_count != 2 || !a64_memory_parts ( static_cast < int32_t > ( part.value ), op, n, flavor, form ) || op != a64_op_member || n != count || form != shape ) {

			whole = false;

			continue;

		}

		int32_t from = k.args [ static_cast < size_t > ( part.first_arg ) ];

		if ( k.exprs [ static_cast < size_t > ( k.args [ static_cast < size_t > ( part.first_arg + 1 ) ] ) ].value != i || ( tuple >= 0 && !k.same ( tuple, from ) ) )
			whole = false;

		tuple = from;

	}

	if ( count == 1 )
		return parts [ 0 ];

	if ( whole && tuple >= 0 )
		return tuple;

	return a64_intrinsic ( k, a64_memory_id ( a64_op_pack, count, 1, shape ), 16, parts, count );

}

void decompiler::arm64_machine::lane_members ( const arm64::operand& list, int32_t count, int32_t shape, int32_t made, uint64_t at ) {

	builder& k = *b;
	uint8_t width = ( shape & 1 ) ? 16 : 8;

	if ( count == 1 ) {

		arm64::operand item;

		item.type = arm64::kind::REG;
		item.size = width == 16 ? arm64::bank::Q : arm64::bank::D;
		item.reg = list.reg;
		put ( item, made );

		return;

	}

	variable& holder = k.vars.emplace ( );
	wchar_t text [ 32 ];

	holder.kind = var_kind::REGISTER;
	holder.size = 16;
	holder.bits = FLOATING;

	int32_t tuple = k.vars.count ( ) - 1;

	if ( k.var_types.count ( ) < k.vars.count ( ) )
		k.var_types.resize ( k.vars.size ( ) );

	a64_code_text ( a64_code ( 1, shape, count ), text, 32 );
	k.var_types [ static_cast < size_t > ( tuple ) ].set ( text );
	emit ( stmt::ASSIGN, k.var_expr ( tuple, 16 ), made, at );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t parts [ 2 ] = { k.var_expr ( tuple, 16 ), k.constant ( i, 4 ) };
		arm64::operand item;

		item.type = arm64::kind::REG;
		item.size = width == 16 ? arm64::bank::Q : arm64::bank::D;
		item.reg = static_cast < uint8_t > ( ( list.reg + i ) & 31 );
		put ( item, a64_intrinsic ( k, a64_memory_id ( a64_op_member, count, 1, shape ), width, parts, 2 ) );

	}

}

bool decompiler::arm64_machine::structure_op ( const arm64::instruction& ins ) {

	const char* text = ins.name;

	if ( ins.count != 2 || ins.operands [ 0 ].type != arm64::kind::LIST || ins.operands [ 1 ].type != arm64::kind::MEM )
		return false;

	if ( !( ( text [ 0 ] == 'l' && text [ 1 ] == 'd' ) || ( text [ 0 ] == 's' && text [ 1 ] == 't' ) ) || text [ 2 ] < '1' || text [ 2 ] > '4' || ( text [ 3 ] && !( text [ 3 ] == 'r' && !text [ 4 ] ) ) )
		return false;

	bool loading = text [ 0 ] == 'l';
	bool replicate = text [ 3 ] == 'r';
	int32_t count = text [ 2 ] - '0';
	const arm64::operand& elements = ins.operands [ 0 ];

	if ( count > 1 || replicate || elements.indexed ) {

		builder& k = *b;
		const arm64::operand& where = ins.operands [ 1 ];
		int32_t shape = elements.indexed ? lane_shape ( elements ) : a64_shape_of ( elements.form );

		if ( shape < 0 || ( !elements.indexed && elements.count != count ) )
			return false;

		if ( !loading )
			flush ( wide_live );

		int32_t address = place_address ( place ( ins, where, 0 ) );
		int32_t width = ( shape & 1 ) ? 16 : 8;

		if ( loading && !elements.indexed ) {

			int32_t list [ 1 ] = { address };

			lane_members ( elements, count, shape, a64_intrinsic ( k, a64_memory_id ( replicate ? a64_op_load_dup : a64_op_load, count, 1, shape ), count == 1 ? static_cast < uint8_t > ( width ) : 16, list, 1 ), ins.address );

		} else if ( loading ) {

			int32_t list [ 3 ] = { address, lane_pack ( elements, count, shape ), k.constant ( elements.lane, 4 ) };

			lane_members ( elements, count, shape, a64_intrinsic ( k, a64_memory_id ( a64_op_load_lane, count, 1, shape ), count == 1 ? static_cast < uint8_t > ( width ) : 16, list, 3 ), ins.address );

		} else {

			int32_t list [ 3 ] = { address, lane_pack ( elements, count, shape ), k.constant ( elements.lane, 4 ) };
			int32_t made = a64_intrinsic ( k, a64_memory_id ( elements.indexed ? a64_op_store_lane : a64_op_store, count, 1, shape ), 4, list, elements.indexed ? 3 : 2 );

			emit ( stmt::EXPR, -1, made, ins.address );

		}

		writeback ( where );

		return true;

	}

	bool load = loading;

	if ( elements.form == arm64::layout::NONE )
		return false;

	const arm64::operand& list = ins.operands [ 0 ];
	const arm64::operand& m = ins.operands [ 1 ];
	arm64::layout form = list.form;
	uint8_t width = form == arm64::layout::B8 || form == arm64::layout::H4 || form == arm64::layout::S2 || form == arm64::layout::D1 ? 8 : 16;

	for ( int32_t i = 0; i < list.count; i++ ) {

		arm64::operand item;

		item.type = arm64::kind::REG;
		item.size = width == 16 ? arm64::bank::Q : arm64::bank::D;
		item.reg = static_cast < uint8_t > ( ( list.reg + i ) & 31 );

		if ( load )
			put ( item, fetch ( place ( ins, m, i * width ), width, 0 ) );
		else
			deposit ( ins, m, i * width, width, item );

	}

	writeback ( m );

	return true;

}

bool decompiler::arm64_machine::atomic_op ( const arm64::instruction& ins ) {

	const char* text = ins.name;
	bool exclusive = ( text [ 0 ] == 's' && text [ 1 ] == 't' && ( ( text [ 2 ] == 'x' && text [ 3 ] == 'r' ) || ( text [ 2 ] == 'l' && text [ 3 ] == 'x' && text [ 4 ] == 'r' ) ) );
	bool adds = text [ 0 ] == 'l' && text [ 1 ] == 'd' && text [ 2 ] == 'a' && text [ 3 ] == 'd' && text [ 4 ] == 'd';
	bool swaps = text [ 0 ] == 's' && text [ 1 ] == 'w' && text [ 2 ] == 'p';
	bool compares = text [ 0 ] == 'c' && text [ 1 ] == 'a' && text [ 2 ] == 's' && ( !text [ 3 ] || text [ 3 ] == 'a' || text [ 3 ] == 'l' || text [ 3 ] == 'b' || text [ 3 ] == 'h' );
	int32_t at = a64_memory_index ( ins );

	if ( ( !exclusive && !adds && !swaps && !compares ) || at != ins.count - 1 || ins.count != 3 || ins.operands [ 0 ].type != arm64::kind::REG || ins.operands [ 1 ].type != arm64::kind::REG )
		return false;

	int32_t length = 0;

	while ( text [ length ] )
		length++;

	uint8_t size = text [ length - 1 ] == 'b' && !exclusive ? 1 : ( text [ length - 1 ] == 'h' ? 2 : a64_width ( ins.operands [ 1 ].size ) );

	if ( exclusive && text [ length - 1 ] == 'b' )
		size = 1;

	flush ( ~0ull );

	int32_t address = place_address ( place ( ins, ins.operands [ at ], 0 ) );
	int32_t made = -1;
	const arm64::operand* target = &ins.operands [ 1 ];

	if ( exclusive ) {

		made = intrinsic ( text [ 2 ] == 'l' ? I_STLXR : I_STXR, 4, stored ( ins.operands [ 1 ], size ), address );
		target = &ins.operands [ 0 ];

	} else if ( adds || swaps )
		made = intrinsic ( adds ? I_XADD : I_XCHG, size, address, stored ( ins.operands [ 0 ], size ) );
	else {

		made = intrinsic ( I_CMPXCHG, size, address, stored ( ins.operands [ 1 ], size ), stored ( ins.operands [ 0 ], size ) );
		target = &ins.operands [ 0 ];

	}

	int32_t slot = a64_slot ( *target );

	if ( slot < 0 ) {

		emit ( stmt::EXPR, -1, made, ins.address );

		return true;

	}

	put ( *target, made );
	materialize ( slot, ins.address );

	return true;

}

bool decompiler::arm64_machine::vector_op ( const arm64::instruction& ins ) {

	builder& k = *b;
	bool lanes = false;

	for ( int32_t i = 0; i < ins.count; i++ ) {

		arm64::kind shape = ins.operands [ i ].type;

		if ( shape == arm64::kind::LIST || shape == arm64::kind::MEM || shape == arm64::kind::LABEL )
			return false;

		if ( shape == arm64::kind::VECTOR || shape == arm64::kind::ELEMENT )
			lanes = true;

	}

	if ( !lanes || !ins.count )
		return false;

	const arm64::operand& target = ins.operands [ 0 ];
	bool inserts = target.type == arm64::kind::ELEMENT;
	int32_t id = arm64_vector_intrinsic ( ins, inserts ? "ins" : ins.name );

	if ( id < 0 )
		return false;

	uint8_t size = target.type == arm64::kind::REG ? a64_width ( target.size ) : ( target.type == arm64::kind::VECTOR && ( target.form == arm64::layout::B8 || target.form == arm64::layout::H4 || target.form == arm64::layout::S2 || target.form == arm64::layout::D1 ) ? 8 : 16 );
	int32_t index = ( id - arm64_vector_base ) / arm64_vector_slots;
	bool real = a64_vector_ops [ index ].flavor == 2;
	base::list < int32_t > list;

	auto lane_value = [ & ] ( const arm64::operand& item ) {

		if ( item.type == arm64::kind::REG && ( item.size == arm64::bank::X || item.size == arm64::bank::W ) )
			return reg_read ( item, a64_width ( item.size ) );

		int32_t slot = a64_slot ( item );

		return slot >= 0 ? family_value ( slot ) : k.constant ( 0, 8 );

	};

	if ( !inserts && a64_vector_ops [ index ].suffix == 2 && ins.count >= 2 && ins.operands [ 1 ].type == arm64::kind::ELEMENT ) {

		const arm64::operand& from = ins.operands [ 1 ];
		int32_t held = family_value ( a64_slot ( from ) );
		const expr whole = k.exprs [ static_cast < size_t > ( held ) ];
		uint8_t element = a64_width ( from.size );

		if ( whole.kind == op::LOAD && whole.size == 16 && whole.a >= 0 && element < 16 ) {

			int32_t where = from.lane ? k.binary ( op::ADD, whole.a, k.constant ( from.lane * element, 8 ), 8 ) : whole.a;
			bool floating_target = target.type == arm64::kind::REG && target.size != arm64::bank::X && target.size != arm64::bank::W;
			int32_t value = k.make ( op::LOAD, element, where, -1, 0, floating_target ? FLOATING : 0 );

			if ( !floating_target && a64_width ( target.size ) > element )
				value = k.cast ( value, a64_width ( target.size ), a64_same_name ( ins.name, "smov" ) ? SIGNED : UNSIGNED );

			put ( target, value );

			return true;

		}

	}

	if ( inserts ) {

		list.push ( ins.count > 1 ? lane_value ( ins.operands [ 1 ] ) : k.constant ( 0, 8 ) );
		list.push ( family_value ( a64_slot ( target ) ) );
		list.push ( k.constant ( target.lane, 4 ) );
		size = 16;

	} else {

		if ( arm64_vector_merges ( id ) )
			list.push ( family_value ( a64_slot ( target ) ) );

		for ( int32_t i = 1; i < ins.count; i++ ) {

			const arm64::operand& item = ins.operands [ i ];

			if ( item.type == arm64::kind::IMM )
				list.push ( k.constant ( item.value, 4 ) );
			else if ( item.type == arm64::kind::FLOAT )
				list.push ( k.make ( op::REAL, 8, -1, -1, a64_expand_float ( item.value, 8 ), FLOATING ) );
			else if ( item.type == arm64::kind::REG || item.type == arm64::kind::VECTOR || item.type == arm64::kind::ELEMENT ) {

				list.push ( lane_value ( item ) );

				if ( item.type == arm64::kind::ELEMENT )
					list.push ( k.constant ( item.lane, 4 ) );

			}

		}

	}

	int32_t made = k.make ( op::INTRINSIC, size, -1, -1, id, real ? FLOATING : 0 );

	k.exprs [ static_cast < size_t > ( made ) ].first_arg = k.args.count ( );

	for ( int32_t value : list )
		k.args.push ( value );

	k.exprs [ static_cast < size_t > ( made ) ].arg_count = list.count ( );
	k.deepen ( made );

	int32_t slot = a64_slot ( target );

	if ( slot < 0 )
		return false;

	if ( size == 16 && k.vector_family ( slot ) )
		k.vars [ static_cast < size_t > ( k.register_var ( slot ) ) ].size = 16;

	regs [ slot ] = made;
	reg_at [ slot ] = now;
	reads [ slot ] = 0;

	if ( slot == 29 )
		frame = false;

	if ( k.exprs [ static_cast < size_t > ( made ) ].depth > 12 )
		materialize ( slot, 0 );

	return true;

}

void decompiler::arm64_machine::opaque ( const arm64::instruction& ins, uint64_t def ) {

	builder& k = *b;
	wchar_t text [ 200 ];

	flush ( ~0ull );

	for ( int32_t slot = 0; slot < machine_slots; slot++ )
		materialize ( slot, ins.address );

	arm64::format_text ( ins, text, 200, k.names ? a64_printer_name : nullptr, k.names );
	k.asm_text.push ( base::text ( text ) );
	emit ( stmt::ASM, k.asm_text.count ( ) - 1, -1, ins.address );

	for ( int32_t slot = 0; slot < machine_slots; slot++ ) {

		if ( def & ( 1ull << slot ) ) {

			regs [ slot ] = -1;
			k.register_var ( slot );

		}

	}

}

void decompiler::arm64_machine::memory_op ( const arm64::instruction& ins, const a64_access& access ) {

	builder& k = *b;
	int32_t at = a64_memory_index ( ins );
	const arm64::operand& m = at >= 0 ? ins.operands [ at ] : ins.operands [ ins.count - 1 ];
	uint8_t size = access.size;

	if ( access.load ) {

		auto widen = [ & ] ( const arm64::operand& target, int32_t value ) {

			if ( access.bits & FLOATING )
				return value;

			uint8_t width = a64_width ( target.size );

			if ( width > size )
				return k.cast ( value, width, ( access.bits & SIGNED ) ? SIGNED : UNSIGNED );

			return value;

		};

		if ( access.pair && ins.count >= 3 ) {

			int32_t low = fetch ( place ( ins, m, 0 ), size, access.bits );
			int32_t high = fetch ( place ( ins, m, size ), size, access.bits );

			put ( ins.operands [ 0 ], widen ( ins.operands [ 0 ], low ) );
			put ( ins.operands [ 1 ], widen ( ins.operands [ 1 ], high ) );

		} else if ( ins.name [ 2 ] == 'x' || ( ins.name [ 2 ] == 'a' && ins.name [ 3 ] == 'x' ) ) {

			flush ( ~0ull );
			put ( ins.operands [ 0 ], widen ( ins.operands [ 0 ], intrinsic ( ins.name [ 2 ] == 'a' ? I_LDAXR : I_LDXR, size, place_address ( place ( ins, m, 0 ) ) ) ) );
			if ( a64_slot ( ins.operands [ 0 ] ) >= 0 )
				materialize ( a64_slot ( ins.operands [ 0 ] ), ins.address );

		} else
			put ( ins.operands [ 0 ], widen ( ins.operands [ 0 ], fetch ( place ( ins, m, 0 ), size, access.bits ) ) );

		writeback ( m );

		return;

	}

	if ( access.pair && ins.count >= 3 ) {

		deposit ( ins, m, 0, size, ins.operands [ 0 ] );
		deposit ( ins, m, size, size, ins.operands [ 1 ] );

	} else
		deposit ( ins, m, 0, size, ins.operands [ 0 ] );

	writeback ( m );

}

void decompiler::arm64_machine::select ( const arm64::instruction& ins, a64 kind ) {

	builder& k = *b;
	const arm64::operand& first = ins.operands [ 0 ];
	uint8_t size = a64_width ( first.size );
	int32_t cond = ins.count && ins.operands [ ins.count - 1 ].type == arm64::kind::COND ? static_cast < int32_t > ( ins.operands [ ins.count - 1 ].value ) : 14;
	int32_t slot = a64_slot ( first );

	if ( kind == a64::CSET || kind == a64::CSETM || kind == a64::CINC ) {

		int32_t bit = k.cast ( k.cast ( test ( cond ), 1, UNSIGNED ), size, UNSIGNED );

		if ( kind == a64::CSET )
			put ( first, bit );
		else if ( kind == a64::CSETM )
			put ( first, k.make ( op::NEG, size, bit ) );
		else
			put ( first, k.binary ( op::ADD, source ( ins, 1, size ), bit, size ) );

		return;

	}

	for ( int32_t held = 0; held < 31; held++ ) {

		int32_t value = regs [ held ];

		if ( held == slot || value < 0 || ( value != flag_a && value != flag_b ) )
			continue;

		op shape = k.exprs [ static_cast < size_t > ( value ) ].kind;

		if ( shape != op::VAR && shape != op::CONST )
			materialize ( held, ins.address );

	}

	bool reuses = false;

	for ( int32_t i = 1; i < ins.count; i++ ) {

		if ( ins.operands [ i ].type == arm64::kind::REG && a64_slot ( ins.operands [ i ] ) == slot )
			reuses = true;

	}

	if ( reuses && slot >= 0 && regs [ slot ] >= 0 && k.exprs [ static_cast < size_t > ( regs [ slot ] ) ].kind != op::VAR )
		materialize ( slot, ins.address );

	bool first_old = ins.count > 1 && ins.operands [ 1 ].type == arm64::kind::REG && a64_slot ( ins.operands [ 1 ] ) == slot;
	bool second_old = ins.count > 2 && ins.operands [ 2 ].type == arm64::kind::REG && a64_slot ( ins.operands [ 2 ] ) == slot;
	int32_t condition_value = test ( cond );
	int32_t yes = -1;
	int32_t no = -1;
	int32_t kept = 0;

	switch ( kind ) {

		case a64::CSEL:
			yes = source ( ins, 1, size );
			no = source ( ins, 2, size );
			kept = second_old ? 1 : ( first_old ? 2 : 0 );
			break;

		case a64::CSINC:
			yes = source ( ins, 1, size );
			no = k.binary ( op::ADD, source ( ins, 2, size ), k.constant ( 1, size ), size );
			kept = first_old ? 2 : 0;
			break;

		case a64::CSINV: {

			yes = source ( ins, 1, size );

			int32_t other = source ( ins, 2, size );

			no = k.exprs [ static_cast < size_t > ( other ) ].kind == op::CONST ? k.constant ( ~k.exprs [ static_cast < size_t > ( other ) ].value, size ) : k.make ( op::NOT, size, other );
			kept = first_old ? 2 : 0;

			break;

		}

		case a64::CSNEG:
			yes = source ( ins, 1, size );
			no = compare_value ( source ( ins, 2, size ), size );
			kept = first_old ? 2 : 0;
			break;

		case a64::CINV:
			no = source ( ins, 1, size );
			yes = k.make ( op::NOT, size, no );
			kept = first_old ? 1 : 0;
			break;

		case a64::CNEG:
			no = source ( ins, 1, size );
			yes = compare_value ( no, size );
			kept = first_old ? 1 : 0;
			break;

		default:
			return;

	}

	choose ( first, condition_value, yes, no, kept, 0, ins.address );

}

void decompiler::arm64_machine::choose ( const arm64::operand& target, int32_t condition_value, int32_t yes, int32_t no, int32_t kept, uint8_t bits, uint64_t at ) {

	builder& k = *b;
	int32_t slot = a64_slot ( target );
	uint8_t size = a64_width ( target.size );

	if ( slot < 0 )
		return;

	if ( bits & FLOATING ) {

		int32_t chosen = k.make ( op::TERNARY, size, condition_value, yes, 0, bits );

		k.exprs [ static_cast < size_t > ( chosen ) ].c = no;
		k.deepen ( chosen );
		put ( target, chosen );

		return;

	}

	if ( kept == 2 ) {

		condition_value = k.negate ( condition_value );
		yes = no;
		kept = 1;

	}

	int32_t own = k.family_var [ slot ];

	if ( !kept && own >= 0 && ( k.references ( condition_value, own, -1 ) || k.references ( yes, own, -1 ) ) ) {

		int32_t chosen = k.make ( op::TERNARY, size, condition_value, yes, 0, bits );

		k.exprs [ static_cast < size_t > ( chosen ) ].c = no;
		k.deepen ( chosen );
		put ( target, chosen );

		return;

	}

	if ( !kept ) {

		int32_t saved_a = guard_a;
		int32_t saved_b = guard_b;

		guard_a = condition_value;
		guard_b = yes;
		put ( target, no );
		materialize ( slot, at );
		condition_value = guard_a;
		yes = guard_b;
		guard_a = saved_a;
		guard_b = saved_b;

	}

	if ( regs [ slot ] >= 0 ) {

		int32_t saved_a = guard_a;
		int32_t saved_b = guard_b;

		guard_a = condition_value;
		guard_b = yes;
		materialize ( slot, at );
		condition_value = guard_a;
		yes = guard_b;
		guard_a = saved_a;
		guard_b = saved_b;

	}

	int32_t old = ( bits & FLOATING ) ? k.cast ( k.var_expr ( k.register_var ( slot ), 0 ), size, FLOATING ) : k.var_expr ( k.register_var ( slot ), size );
	int32_t chosen = k.make ( op::TERNARY, size, condition_value, yes, 0, bits );

	k.exprs [ static_cast < size_t > ( chosen ) ].c = old;
	k.deepen ( chosen );
	put ( target, chosen );
	materialize ( slot, at );

}

void decompiler::arm64_machine::conditional_compare ( const arm64::instruction& ins, a64 kind ) {

	if ( ins.count < 4 )
		return;

	int32_t cond = static_cast < int32_t > ( ins.operands [ 3 ].value );
	uint8_t nzcv = static_cast < uint8_t > ( ins.operands [ 2 ].value & 15 );
	int32_t chain = test ( cond );
	const arm64::operand& left = ins.operands [ 0 ];
	uint8_t size = a64_width ( left.size );

	if ( kind == a64::FCCMP || kind == a64::FCCMPE )
		set_flags ( 4, fp_source ( ins, 0, size ), fp_source ( ins, 1, size ), size );
	else {

		int32_t a = source ( ins, 0, size );
		int32_t c = source ( ins, 1, size );

		set_flags ( 1, a, kind == a64::CCMN ? compare_value ( c, size ) : c, size );

	}

	flag_c = chain;
	flag_nzcv = nzcv;

}

void decompiler::arm64_machine::bitfield ( const arm64::instruction& ins, a64 kind ) {

	builder& k = *b;
	const arm64::operand& first = ins.operands [ 0 ];
	uint8_t size = a64_width ( first.size );
	int32_t total = size * 8;

	if ( kind == a64::SXTB || kind == a64::SXTH || kind == a64::SXTW || kind == a64::UXTB || kind == a64::UXTH ) {

		uint8_t narrow = kind == a64::SXTB || kind == a64::UXTB ? 1 : ( kind == a64::SXTH || kind == a64::UXTH ? 2 : 4 );
		bool sign = kind == a64::SXTB || kind == a64::SXTH || kind == a64::SXTW;
		int32_t value = source ( ins, 1, 8 );

		if ( k.exprs [ static_cast < size_t > ( value ) ].size > narrow )
			value = k.cast ( value, narrow, 0 );

		put ( first, k.cast ( value, size, sign ? SIGNED : UNSIGNED ) );

		return;

	}

	if ( kind == a64::BFC ) {

		int64_t lsb = ins.operands [ 1 ].value;
		int64_t width = ins.operands [ 2 ].value;
		uint64_t mask = ( width >= 64 ? ~0ull : ( 1ull << width ) - 1 ) << lsb;

		put ( first, k.binary ( op::AND, reg_read ( first, size ), k.constant ( static_cast < int64_t > ( ~mask ), size ), size ) );

		return;

	}

	if ( ins.count < 4 ) {

		opaque ( ins, a64_bit ( a64_slot ( first ) ) );

		return;

	}

	int32_t value = source ( ins, 1, size );
	int32_t lsb = static_cast < int32_t > ( ins.operands [ 2 ].value );
	int32_t width = static_cast < int32_t > ( ins.operands [ 3 ].value );
	uint64_t mask = width >= 64 ? ~0ull : ( 1ull << width ) - 1;

	auto shifted = [ & ] ( int32_t e, int32_t amount, uint8_t bits ) {

		return amount ? k.binary ( op::SHR, e, k.constant ( amount, 1 ), size, bits ) : e;

	};

	auto lifted = [ & ] ( int32_t e, int32_t amount ) {

		return amount ? k.binary ( op::SHL, e, k.constant ( amount, 1 ), size ) : e;

	};

	switch ( kind ) {

		case a64::UBFX:

			if ( ( width == 8 || width == 16 || width == 32 ) && !( lsb & 7 ) ) {

				put ( first, k.cast ( k.cast ( shifted ( value, lsb, UNSIGNED ), static_cast < uint8_t > ( width / 8 ), UNSIGNED ), size, UNSIGNED ) );

				return;

			}

			put ( first, lsb + width >= total ? shifted ( value, lsb, UNSIGNED ) : k.binary ( op::AND, shifted ( value, lsb, UNSIGNED ), k.constant ( static_cast < int64_t > ( mask ), size ), size ) );
			return;

		case a64::SBFX:

			if ( ( width == 8 || width == 16 || width == 32 ) && !( lsb & 7 ) ) {

				put ( first, k.cast ( k.cast ( shifted ( value, lsb, UNSIGNED ), static_cast < uint8_t > ( width / 8 ), 0 ), size, SIGNED ) );

				return;

			}

			if ( width == 1 && lsb == 0 ) {

				const expr& bit = k.exprs [ static_cast < size_t > ( value ) ];
				int32_t inner = bit.kind == op::CAST ? bit.a : -1;

				while ( inner >= 0 && k.exprs [ static_cast < size_t > ( inner ) ].kind == op::CAST )
					inner = k.exprs [ static_cast < size_t > ( inner ) ].a;

				if ( inner >= 0 && k.exprs [ static_cast < size_t > ( inner ) ].kind >= op::EQ && k.exprs [ static_cast < size_t > ( inner ) ].kind <= op::LOR ) {

					put ( first, k.make ( op::NEG, size, value ) );

					return;

				}

			}

			put ( first, k.binary ( op::SHR, lifted ( value, total - lsb - width ), k.constant ( total - width, 1 ), size, SIGNED ) );
			return;

		case a64::UBFIZ:

			if ( width == 32 && size == 8 ) {

				int32_t narrow = k.exprs [ static_cast < size_t > ( value ) ].size > 4 ? k.cast ( value, 4, 0 ) : value;

				put ( first, lifted ( k.cast ( narrow, 8, UNSIGNED ), lsb ) );

				return;

			}

			put ( first, lifted ( lsb + width >= total ? value : k.binary ( op::AND, value, k.constant ( static_cast < int64_t > ( mask ), size ), size ), lsb ) );
			return;

		case a64::SBFIZ:

			if ( ( width == 32 || width == 16 || width == 8 ) && size * 8 > width ) {

				int32_t narrow = k.exprs [ static_cast < size_t > ( value ) ].size > width / 8 ? k.cast ( value, static_cast < uint8_t > ( width / 8 ), 0 ) : value;

				put ( first, lifted ( k.cast ( narrow, size, SIGNED ), lsb ) );

				return;

			}

			put ( first, lifted ( k.binary ( op::SHR, lifted ( value, total - width ), k.constant ( total - width, 1 ), size, SIGNED ), lsb ) );
			return;

		case a64::BFI: {

			int32_t old = reg_read ( first, size );
			int32_t kept = k.binary ( op::AND, old, k.constant ( static_cast < int64_t > ( ~( mask << lsb ) ), size ), size );

			put ( first, k.binary ( op::OR, kept, lifted ( k.binary ( op::AND, value, k.constant ( static_cast < int64_t > ( mask ), size ), size ), lsb ), size ) );
			return;

		}

		case a64::BFXIL: {

			int32_t old = reg_read ( first, size );
			int32_t kept = k.binary ( op::AND, old, k.constant ( static_cast < int64_t > ( ~mask ), size ), size );

			put ( first, k.binary ( op::OR, kept, k.binary ( op::AND, shifted ( value, lsb, UNSIGNED ), k.constant ( static_cast < int64_t > ( mask ), size ), size ), size ) );
			return;

		}

		default:
			opaque ( ins, a64_bit ( a64_slot ( first ) ) );
			return;

	}

}

void decompiler::arm64_machine::floating ( const arm64::instruction& ins, a64 kind ) {

	builder& k = *b;
	const arm64::operand& first = ins.operands [ 0 ];
	uint8_t width = a64_width ( first.size );
	bool general = first.size == arm64::bank::X || first.size == arm64::bank::W;
	uint64_t written = a64_bit ( a64_slot ( first ) );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		arm64::kind shape = ins.operands [ i ].type;

		if ( shape == arm64::kind::VECTOR || shape == arm64::kind::ELEMENT || shape == arm64::kind::LIST || ( shape == arm64::kind::REG && ins.operands [ i ].size == arm64::bank::Q ) || ( shape == arm64::kind::REG && ins.operands [ i ].size == arm64::bank::H && kind != a64::FCVT ) ) {

			if ( !vector_op ( ins ) )
				opaque ( ins, written );

			return;

		}

	}

	auto rounded = [ & ] ( int32_t value, uint8_t from, int32_t single, int32_t twin ) {

		int32_t made = intrinsic ( from == 4 ? single : twin, from, value );

		k.exprs [ static_cast < size_t > ( made ) ].bits |= FLOATING;

		return made;

	};

	auto unary = [ & ] ( int32_t single, int32_t twin ) {

		put ( first, rounded ( fp_source ( ins, 1, width ), width, single, twin ) );

	};

	switch ( kind ) {

		case a64::FMOV: {

			if ( ins.count < 2 )
				break;

			const arm64::operand& from = ins.operands [ 1 ];
			bool from_general = from.type == arm64::kind::REG && ( from.size == arm64::bank::X || from.size == arm64::bank::W );

			if ( general && !from_general ) {

				int32_t raw = from.type == arm64::kind::REG ? family_value ( a64_slot ( from ) ) : fp_source ( ins, 1, width );
				const expr& held = k.exprs [ static_cast < size_t > ( raw ) ];

				if ( held.kind == op::REAL )
					raw = k.constant ( held.value, width );
				else if ( ( held.bits & FLOATING ) && from.type == arm64::kind::REG )
					raw = fp_source ( ins, 1, a64_width ( from.size ) );

				put ( first, k.cast ( raw, width, 0 ) );

				return;

			}

			if ( !general && from_general ) {

				int32_t value = reg_read ( from, a64_width ( from.size ) );
				const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

				if ( held.kind == op::CONST )
					put ( first, k.make ( op::REAL, width, -1, -1, held.value, FLOATING ) );
				else
					put ( first, k.make ( op::CAST, width, value, -1, 0, FLOATING | POINTER ) );

				return;

			}

			put ( first, fp_source ( ins, 1, width ) );
			return;

		}

		case a64::FADD:
		case a64::FSUB:
		case a64::FMUL:
		case a64::FDIV: {

			op shape = kind == a64::FADD ? op::ADD : ( kind == a64::FSUB ? op::SUB : ( kind == a64::FMUL ? op::MUL : op::DIV ) );

			put ( first, k.binary ( shape, fp_source ( ins, 1, width ), fp_source ( ins, 2, width ), width, FLOATING ) );
			return;

		}

		case a64::FNMUL:
			put ( first, k.make ( op::NEG, width, k.binary ( op::MUL, fp_source ( ins, 1, width ), fp_source ( ins, 2, width ), width, FLOATING ), -1, 0, FLOATING ) );
			return;

		case a64::FNEG:
			put ( first, k.make ( op::NEG, width, fp_source ( ins, 1, width ), -1, 0, FLOATING ) );
			return;

		case a64::FABS:
			unary ( I_FABSF, I_FABS );
			return;

		case a64::FSQRT:
			unary ( I_SQRTF, I_SQRT );
			return;

		case a64::FRINTM:
			unary ( I_FLOORF, I_FLOOR );
			return;

		case a64::FRINTP:
			unary ( I_CEILF, I_CEIL );
			return;

		case a64::FRINTZ:
			unary ( I_TRUNCF, I_TRUNC );
			return;

		case a64::FRINTA:
			unary ( I_ROUNDF, I_ROUND );
			return;

		case a64::FRINTN:
		case a64::FRINTX:
			unary ( I_RINTF, I_RINT );
			return;

		case a64::FRINTI:
			unary ( I_NEARBYINTF, I_NEARBYINT );
			return;

		case a64::FMADD:
		case a64::FMSUB:
		case a64::FNMADD:
		case a64::FNMSUB: {

			int32_t product = k.binary ( op::MUL, fp_source ( ins, 1, width ), fp_source ( ins, 2, width ), width, FLOATING );
			int32_t addend = fp_source ( ins, 3, width );
			int32_t value = -1;

			if ( kind == a64::FMADD )
				value = k.binary ( op::ADD, product, addend, width, FLOATING );
			else if ( kind == a64::FMSUB )
				value = k.binary ( op::SUB, addend, product, width, FLOATING );
			else if ( kind == a64::FNMADD )
				value = k.binary ( op::SUB, k.make ( op::NEG, width, product, -1, 0, FLOATING ), addend, width, FLOATING );
			else
				value = k.binary ( op::SUB, product, addend, width, FLOATING );

			put ( first, value );
			return;

		}

		case a64::FMAX:
		case a64::FMAXNM:
		case a64::FMIN:
		case a64::FMINNM: {

			bool lower = kind == a64::FMIN || kind == a64::FMINNM;
			int32_t value = intrinsic ( width == 4 ? ( lower ? I_FMINF : I_FMAXF ) : ( lower ? I_FMIN : I_FMAX ), width, fp_source ( ins, 1, width ), fp_source ( ins, 2, width ) );

			k.exprs [ static_cast < size_t > ( value ) ].bits |= FLOATING;
			put ( first, value );
			return;

		}

		case a64::FCVT: {

			if ( ins.count < 2 || first.size == arm64::bank::H || ins.operands [ 1 ].size == arm64::bank::H )
				break;

			uint8_t from = a64_width ( ins.operands [ 1 ].size );

			put ( first, k.make ( op::CAST, width, fp_source ( ins, 1, from ), -1, 0, FLOATING ) );
			return;

		}

		case a64::SCVTF:
		case a64::UCVTF: {

			if ( ins.count != 2 || general || ins.operands [ 1 ].type != arm64::kind::REG )
				break;

			uint8_t from = a64_width ( ins.operands [ 1 ].size );

			if ( ins.operands [ 1 ].size != arm64::bank::X && ins.operands [ 1 ].size != arm64::bank::W ) {

				int32_t held = family_value ( a64_slot ( ins.operands [ 1 ] ) );

				if ( k.exprs [ static_cast < size_t > ( held ) ].kind == op::CAST && k.exprs [ static_cast < size_t > ( held ) ].bits == ( FLOATING | POINTER ) )
					held = k.exprs [ static_cast < size_t > ( held ) ].a;

				int32_t raw = k.cast ( held, from, kind == a64::SCVTF ? SIGNED : UNSIGNED );

				put ( first, k.make ( op::CAST, width, raw, -1, 0, FLOATING ) );

				return;

			}

			put ( first, k.make ( op::CAST, width, k.cast ( source ( ins, 1, from ), from, kind == a64::SCVTF ? SIGNED : UNSIGNED ), -1, 0, FLOATING ) );
			return;

		}

		case a64::FCVTZS:
		case a64::FCVTZU:
		case a64::FCVTAS:
		case a64::FCVTAU:
		case a64::FCVTMS:
		case a64::FCVTMU:
		case a64::FCVTPS:
		case a64::FCVTPU:
		case a64::FCVTNS:
		case a64::FCVTNU: {

			if ( ins.count != 2 || !general )
				break;

			bool sign = kind == a64::FCVTZS || kind == a64::FCVTAS || kind == a64::FCVTMS || kind == a64::FCVTPS || kind == a64::FCVTNS;
			uint8_t from = a64_width ( ins.operands [ 1 ].size );
			int32_t value = fp_source ( ins, 1, from );

			if ( kind == a64::FCVTAS || kind == a64::FCVTAU )
				value = rounded ( value, from, I_ROUNDF, I_ROUND );
			else if ( kind == a64::FCVTMS || kind == a64::FCVTMU )
				value = rounded ( value, from, I_FLOORF, I_FLOOR );
			else if ( kind == a64::FCVTPS || kind == a64::FCVTPU )
				value = rounded ( value, from, I_CEILF, I_CEIL );
			else if ( kind == a64::FCVTNS || kind == a64::FCVTNU )
				value = rounded ( value, from, I_RINTF, I_RINT );

			put ( first, k.make ( op::CAST, width, value, -1, 0, sign ? SIGNED : UNSIGNED ) );
			return;

		}

		case a64::FCMP:
		case a64::FCMPE:
			set_flags ( 4, fp_source ( ins, 0, width ), fp_source ( ins, 1, width ), width );
			return;

		case a64::FCCMP:
		case a64::FCCMPE:
			conditional_compare ( ins, kind );
			return;

		case a64::FCSEL: {

			int32_t cond = ins.count >= 4 ? static_cast < int32_t > ( ins.operands [ 3 ].value ) : 14;
			int32_t slot = a64_slot ( first );
			bool first_old = a64_slot ( ins.operands [ 1 ] ) == slot;
			bool second_old = a64_slot ( ins.operands [ 2 ] ) == slot;

			choose ( first, test ( cond ), fp_source ( ins, 1, width ), fp_source ( ins, 2, width ), second_old ? 1 : ( first_old ? 2 : 0 ), FLOATING, ins.address );
			return;

		}

		default:
			break;

	}

	opaque ( ins, written );

}

void decompiler::arm64_machine::step ( const arm64::instruction& ins, a64 kind, uint64_t live_after, uint64_t def ) {

	builder& k = *b;

	wide_live = live_after;
	now = ins.address;

	if ( !ins.count && kind != a64::NOP && kind != a64::RET ) {

		if ( kind == a64::OTHER )
			opaque ( ins, def );

		return;

	}

	const arm64::operand& first = ins.operands [ 0 ];
	bool general = first.type == arm64::kind::REG && ( first.size == arm64::bank::X || first.size == arm64::bank::W );
	uint8_t size = first.type == arm64::kind::REG ? a64_width ( first.size ) : 8;
	bool lanes = false;

	for ( int32_t i = 0; i < ins.count; i++ )
		lanes = lanes || ins.operands [ i ].type == arm64::kind::VECTOR || ins.operands [ i ].type == arm64::kind::ELEMENT || ins.operands [ i ].type == arm64::kind::LIST;

	if ( lanes && kind != a64::MOV && kind != a64::LOAD && kind != a64::STORE && kind != a64::BL && kind != a64::BLR ) {

		if ( !structure_op ( ins ) && !vector_op ( ins ) )
			opaque ( ins, def );

		return;

	}

	switch ( kind ) {

		case a64::NOP:
		case a64::B:
		case a64::BCOND:
		case a64::CBZ:
		case a64::CBNZ:
		case a64::TBZ:
		case a64::TBNZ:
		case a64::RET:
		case a64::BR:
			return;

		case a64::BL:
		case a64::BLR: {

			uint64_t direct = kind == a64::BL ? ins.target ( ) : 0;
			wchar_t name [ 200 ];

			if ( direct && k.names->name ( direct, true, name, 200 ) && ( base::same_text ( name, L"__chkstk" ) || base::same_text ( name, L"__chkstk_arm64" ) ) )
				return;

			flush ( ~a64_clobbered );

			int32_t made = call ( ins, direct );

			if ( cookie_call ( made ) || guard_call ( made, direct ) ) {

				forget_calls ( );

				return;

			}

			forget_calls ( );
			finish_call ( ins, made );

			return;

		}

		case a64::MOV: {

			if ( ins.count < 2 )
				break;

			const arm64::operand& from = ins.operands [ 1 ];

			if ( general ) {

				if ( first.reg == 29 && first.size == arm64::bank::X && a64_stack ( from ) ) {

					frame = true;
					frame_delta = delta;
					note_frame ( );

					return;

				}

				if ( a64_stack ( first ) ) {

					if ( from.type == arm64::kind::REG && from.reg == 29 && frame )
						delta = frame_delta;

					return;

				}

				if ( from.type == arm64::kind::REG && ( from.size == arm64::bank::X || from.size == arm64::bank::W ) ) {

					put ( first, source ( ins, 1, size ) );

					return;

				}

				if ( from.type == arm64::kind::IMM ) {

					put ( first, source ( ins, 1, size ) );

					return;

				}

				if ( from.type == arm64::kind::ELEMENT && from.lane == 0 ) {

					put ( first, k.cast ( family_value ( a64_slot ( from ) ), size, 0 ) );

					return;

				}

				break;

			}

			if ( first.type == arm64::kind::VECTOR && from.type == arm64::kind::VECTOR ) {

				put ( first, family_value ( a64_slot ( from ) ) );

				return;

			}

			if ( first.type == arm64::kind::REG && from.type == arm64::kind::ELEMENT && from.lane == 0 && first.size != arm64::bank::Q ) {

				put ( first, k.cast ( family_value ( a64_slot ( from ) ), size, FLOATING ) );

				return;

			}

			break;

		}

		case a64::MVN: {

			int32_t value = source ( ins, 1, size );
			const expr& held = k.exprs [ static_cast < size_t > ( value ) ];

			put ( first, held.kind == op::CONST ? k.constant ( ~held.value, size ) : k.make ( op::NOT, size, value ) );
			return;

		}

		case a64::MOVZ:
		case a64::MOVN: {

			if ( ins.count < 2 )
				break;

			uint64_t value = static_cast < uint64_t > ( ins.operands [ 1 ].value ) << ins.operands [ 1 ].amount;

			put ( first, k.constant ( static_cast < int64_t > ( kind == a64::MOVN ? ~value : value ), size ) );
			return;

		}

		case a64::MOVK: {

			if ( ins.count < 2 )
				break;

			uint32_t shift_by = ins.operands [ 1 ].amount;
			uint64_t piece = static_cast < uint64_t > ( ins.operands [ 1 ].value & 0xFFFF ) << shift_by;
			uint64_t mask = 0xFFFFull << shift_by;
			int32_t old = reg_read ( first, size );
			const expr& held = k.exprs [ static_cast < size_t > ( old ) ];

			if ( held.kind == op::CONST ) {

				uint64_t merged = ( static_cast < uint64_t > ( held.value ) & ~mask ) | piece;
				int32_t made = k.constant ( static_cast < int64_t > ( merged ), size );

				if ( size == 8 && merged >= 0x10000 && k.file->section_at ( merged ) >= 0 )
					k.exprs [ static_cast < size_t > ( made ) ].bits |= POINTER;

				put ( first, made );

				return;

			}

			put ( first, k.binary ( op::OR, k.binary ( op::AND, old, k.constant ( static_cast < int64_t > ( ~mask ), size ), size ), k.constant ( static_cast < int64_t > ( piece ), size ), size ) );
			return;

		}

		case a64::ADR:
		case a64::ADRP:

			if ( ins.count < 2 )
				break;

			put ( first, k.make ( op::CONST, 8, -1, -1, ins.operands [ 1 ].value, POINTER ) );
			return;

		case a64::ADD:
		case a64::ADDS:
		case a64::SUB:
		case a64::SUBS: {

			if ( ins.count < 3 )
				break;

			const arm64::operand& left = ins.operands [ 1 ];
			const arm64::operand& right = ins.operands [ 2 ];
			bool minus = kind == a64::SUB || kind == a64::SUBS;
			bool flagged = kind == a64::ADDS || kind == a64::SUBS;
			int64_t amount = right.type == arm64::kind::IMM ? ( right.modifier == arm64::shift::LSL ? static_cast < int64_t > ( static_cast < uint64_t > ( right.value ) << right.amount ) : right.value ) : 0;

			if ( a64_stack ( first ) && !flagged ) {

				if ( right.type == arm64::kind::IMM ) {

					if ( a64_stack ( left ) )
						delta += minus ? -amount : amount;
					else if ( left.type == arm64::kind::REG && left.reg == 29 && frame )
						delta = frame_delta + ( minus ? -amount : amount );

				} else if ( a64_stack ( left ) ) {

					int32_t value = source ( ins, 2, 8 );

					if ( k.exprs [ static_cast < size_t > ( value ) ].kind == op::CONST )
						delta += minus ? -k.exprs [ static_cast < size_t > ( value ) ].value : k.exprs [ static_cast < size_t > ( value ) ].value;

				}

				return;

			}

			if ( first.reg == 29 && first.size == arm64::bank::X && !flagged && a64_stack ( left ) && right.type == arm64::kind::IMM ) {

				frame = true;
				frame_delta = delta + ( minus ? -amount : amount );
				note_frame ( );

				return;

			}

			int64_t base_offset = 0;

			if ( !flagged && right.type == arm64::kind::IMM && left.type == arm64::kind::REG && left.size == arm64::bank::X && stack_of ( left.reg, base_offset ) && ( left.reg == 31 || left.reg == 29 || regs [ left.reg ] >= 0 ) ) {

				put ( first, k.make ( op::ADDRESS, 8, -1, -1, k.stack_var ( base_offset + ( minus ? -amount : amount ), unsized_addresses ? 0 : 8 ), POINTER ) );

				return;

			}

			int32_t a = source ( ins, 1, size );
			int32_t c = source ( ins, 2, size );
			const expr& x = k.exprs [ static_cast < size_t > ( a ) ];
			const expr& y = k.exprs [ static_cast < size_t > ( c ) ];
			int32_t value = -1;

			if ( x.kind == op::CONST && y.kind == op::CONST && !flagged ) {

				int64_t folded = minus ? x.value - y.value : x.value + y.value;
				uint8_t pointer = static_cast < uint8_t > ( ( x.bits | y.bits ) & POINTER );

				value = k.constant ( folded, size );

				if ( pointer || ( size == 8 && static_cast < uint64_t > ( folded ) >= 0x10000 && k.file->section_at ( static_cast < uint64_t > ( folded ) ) >= 0 ) )
					k.exprs [ static_cast < size_t > ( value ) ].bits |= POINTER;

			} else
				value = k.binary ( minus ? op::SUB : op::ADD, a, c, size );

			if ( !minus && !flagged && size == 4 ) {

				for ( int32_t side = 0; side < 2; side++ ) {

					int32_t subject = -1;
					int32_t other = -1;
					int64_t factor = 0;
					int64_t sign_factor = 0;
					int64_t shift = 0;
					int64_t sign_shift = 0;
					uint8_t bits = 0;
					uint8_t sign_bits = 0;

					if ( !a64_shifted_product ( k, side ? c : a, subject, factor, shift, bits ) || !a64_shifted_product ( k, side ? a : c, other, sign_factor, sign_shift, sign_bits ) )
						continue;

					if ( sign_shift != 63 || shift < 32 || shift > 62 || factor != sign_factor || factor <= 0 || bits != SIGNED || !same_tree ( k, subject, other, 0 ) || k.exprs [ static_cast < size_t > ( a64_bare ( k, side ? c : a ) ) ].size != 8 )
						continue;

					double scale = 1.0;

					for ( int32_t i = 0; i < shift; i++ )
						scale *= 2.0;

					int64_t divisor = static_cast < int64_t > ( scale / static_cast < double > ( factor ) + 0.5 );

					if ( a64_signed_quotient ( factor, static_cast < int32_t > ( shift ), divisor ) ) {

						value = k.make ( op::DIV, 4, subject, k.constant ( divisor, 4 ), 0, SIGNED );

						break;

					}

				}

			}

			if ( !a64_zero ( first ) )
				put ( first, value );

			if ( kind == a64::SUBS ) {

				set_flags ( 1, a, c, size );
				flag_result = a64_zero ( first ) ? -1 : value;

			} else if ( kind == a64::ADDS ) {

				if ( y.kind == op::CONST && y.value != 0 )
					set_flags ( 1, a, compare_value ( c, size ), size );
				else
					set_flags ( 3, value, -1, size );

				flag_result = a64_zero ( first ) ? -1 : value;

			}

			return;

		}

		case a64::CMP:
			set_flags ( 1, source ( ins, 0, size ), source ( ins, 1, size ), size );
			return;

		case a64::CMN: {

			int32_t a = source ( ins, 0, size );

			set_flags ( 1, a, compare_value ( source ( ins, 1, size ), size ), size );
			return;

		}

		case a64::NEG:
		case a64::NEGS: {

			int32_t value = compare_value ( source ( ins, 1, size ), size );

			put ( first, value );

			if ( kind == a64::NEGS ) {

				set_flags ( 3, value, -1, size );
				flag_negated = true;

			}

			return;

		}

		case a64::ADC:
		case a64::ADCS:
		case a64::SBC:
		case a64::SBCS:
		case a64::NGC: {

			bool add = kind == a64::ADC || kind == a64::ADCS;
			int32_t carry = k.cast ( k.cast ( test ( add ? 2 : 3 ), 1, UNSIGNED ), size, UNSIGNED );
			int32_t left = kind == a64::NGC ? k.constant ( 0, size ) : source ( ins, 1, size );
			int32_t right = source ( ins, kind == a64::NGC ? 1 : 2, size );
			int32_t value = add ? k.binary ( op::ADD, k.binary ( op::ADD, left, right, size ), carry, size ) : k.binary ( op::SUB, k.binary ( op::SUB, left, right, size ), carry, size );

			put ( first, value );

			if ( kind == a64::ADCS || kind == a64::SBCS )
				set_flags ( 3, value, -1, size );

			return;

		}

		case a64::AND:
		case a64::ANDS:
		case a64::ORR:
		case a64::EOR:
		case a64::BIC:
		case a64::BICS:
		case a64::ORN:
		case a64::EON: {

			if ( ins.count < 3 )
				break;

			op shape = kind == a64::ORR || kind == a64::ORN ? op::OR : ( kind == a64::EOR || kind == a64::EON ? op::XOR : op::AND );
			int32_t a = source ( ins, 1, size );
			int32_t c = source ( ins, 2, size );

			if ( kind == a64::BIC || kind == a64::BICS || kind == a64::ORN || kind == a64::EON ) {

				const expr& held = k.exprs [ static_cast < size_t > ( c ) ];

				c = held.kind == op::CONST ? k.constant ( ~held.value, size ) : k.make ( op::NOT, size, c );

			}

			if ( kind == a64::AND && a64_stack ( first ) )
				return;

			if ( kind == a64::AND ) {

				const expr shifted = k.exprs [ static_cast < size_t > ( a ) ];
				const expr mask = k.exprs [ static_cast < size_t > ( c ) ];

				if ( shifted.kind == op::SHR && !( shifted.bits & SIGNED ) && shifted.b >= 0 && k.exprs [ static_cast < size_t > ( shifted.b ) ].kind == op::CONST && mask.kind == op::CONST && mask.value ) {

					int64_t amount = k.exprs [ static_cast < size_t > ( shifted.b ) ].value;
					uint64_t top = size == 8 ? ~0ull : 0xFFFFFFFFull;
					uint64_t field = static_cast < uint64_t > ( mask.value ) & top;
					int32_t low = 0;

					while ( low < 8 && !( field & ( 1ull << low ) ) )
						low++;

					if ( amount > 0 && amount < size * 8 && low > 0 && low < 8 && field == ( ( top >> amount ) & ~( ( 1ull << low ) - 1 ) ) ) {

						int32_t deeper = k.binary ( op::SHR, shifted.a, k.constant ( amount + low, 1 ), size, UNSIGNED );

						put ( first, k.binary ( op::MUL, deeper, k.constant ( 1ll << low, size ), size ) );

						return;

					}

				}

			}

			int32_t value = select_fold ( shape, a, c, size );

			if ( value < 0 )
				value = k.binary ( shape, a, c, size );

			put ( first, value );

			if ( kind == a64::ANDS || kind == a64::BICS )
				set_flags ( 2, a, c, size );

			return;

		}

		case a64::TST: {

			int32_t a = source ( ins, 0, size );

			if ( ins.count >= 2 && ins.operands [ 1 ].type == arm64::kind::REG && ins.operands [ 1 ].reg == first.reg && !ins.operands [ 1 ].amount ) {

				set_flags ( 2, a, a, size );

				return;

			}

			set_flags ( 2, a, source ( ins, 1, size ), size );
			return;

		}

		case a64::LSL:
		case a64::LSR:
		case a64::ASR:
		case a64::ROR: {

			if ( ins.count < 3 )
				break;

			int32_t a = kind == a64::LSR || kind == a64::ASR ? product_read ( ins, 1, size ) : source ( ins, 1, size );
			int32_t c = source ( ins, 2, 1 );

			if ( kind == a64::LSL ) {

				put ( first, k.binary ( op::SHL, a, c, size ) );

				return;

			}

			if ( kind == a64::ROR ) {

				put ( first, intrinsic ( I_ROTR, size, a, c ) );

				return;

			}

			const expr amount = k.exprs [ static_cast < size_t > ( c ) ];
			const expr product = k.exprs [ static_cast < size_t > ( a ) ];

			if ( kind == a64::LSR && amount.kind == op::CONST && product.kind == op::MUL && product.size == 8 && product.a >= 0 && product.b >= 0 ) {

				int32_t magic = k.exprs [ static_cast < size_t > ( product.b ) ].kind == op::CONST ? product.b : ( k.exprs [ static_cast < size_t > ( product.a ) ].kind == op::CONST ? product.a : -1 );
				int32_t subject = magic == product.b ? product.a : product.b;

				while ( magic >= 0 && subject >= 0 && k.exprs [ static_cast < size_t > ( subject ) ].kind == op::CAST && k.exprs [ static_cast < size_t > ( subject ) ].size == 8 && !( k.exprs [ static_cast < size_t > ( subject ) ].bits & SIGNED ) )
					subject = k.exprs [ static_cast < size_t > ( subject ) ].a;

				uint64_t factor = magic >= 0 ? static_cast < uint64_t > ( k.exprs [ static_cast < size_t > ( magic ) ].value ) : 0;
				uint64_t divisor = magic >= 0 && subject >= 0 && k.exprs [ static_cast < size_t > ( subject ) ].size == 4 ? magic_divisor32 ( factor, static_cast < int32_t > ( amount.value ) ) : 0;

				if ( divisor && a64_unsigned_quotient ( factor, static_cast < int32_t > ( amount.value ), divisor, false ) ) {

					put ( first, k.cast ( k.make ( op::DIV, 4, subject, k.constant ( static_cast < int64_t > ( divisor ), 4 ), 0, UNSIGNED ), size, UNSIGNED ) );

					return;

				}

			}

			if ( kind == a64::LSR && amount.kind == op::CONST && size == 4 ) {

				int32_t quotient = added_quotient ( a, amount.value );

				if ( quotient >= 0 ) {

					put ( first, quotient );

					return;

				}

			}

			if ( kind == a64::ASR && amount.kind == op::CONST && amount.value == 1 ) {

				int32_t half = halved ( a );

				if ( half >= 0 ) {

					put ( first, half );

					return;

				}

			}

			put ( first, k.binary ( op::SHR, a, c, size, kind == a64::ASR ? SIGNED : UNSIGNED ) );
			return;

		}

		case a64::EXTR: {

			if ( ins.count < 4 )
				break;

			int32_t lsb = static_cast < int32_t > ( ins.operands [ 3 ].value );
			int32_t high = source ( ins, 1, size );
			int32_t low = source ( ins, 2, size );

			put ( first, k.binary ( op::OR, k.binary ( op::SHL, high, k.constant ( size * 8 - lsb, 1 ), size ), k.binary ( op::SHR, low, k.constant ( lsb, 1 ), size, UNSIGNED ), size ) );
			return;

		}

		case a64::SXTB:
		case a64::SXTH:
		case a64::SXTW:
		case a64::UXTB:
		case a64::UXTH:
		case a64::UBFX:
		case a64::SBFX:
		case a64::UBFIZ:
		case a64::SBFIZ:
		case a64::BFI:
		case a64::BFXIL:
		case a64::BFC:
			bitfield ( ins, kind );
			return;

		case a64::MUL:
		case a64::MNEG:
		case a64::MADD:
		case a64::MSUB: {

			if ( ins.count < 3 )
				break;

			int32_t a = source ( ins, 1, size );
			int32_t c = source ( ins, 2, size );

			if ( kind == a64::MSUB && ins.count >= 4 ) {

				int32_t whole = source ( ins, 3, size );

				for ( int32_t side = 0; side < 2; side++ ) {

					int32_t quotient = side ? c : a;
					int32_t divisor = side ? a : c;

					while ( quotient >= 0 && k.exprs [ static_cast < size_t > ( quotient ) ].kind == op::CAST && !( k.exprs [ static_cast < size_t > ( quotient ) ].bits & ( SIGNED | FLOATING ) ) )
						quotient = k.exprs [ static_cast < size_t > ( quotient ) ].a;

					const expr division = k.exprs [ static_cast < size_t > ( quotient ) ];

					if ( division.kind == op::DIV && division.a >= 0 && division.b >= 0 && same_tree ( k, division.b, divisor, 0 ) && same_tree ( k, division.a, whole, 0 ) ) {

						put ( first, k.make ( op::MOD, size, whole, divisor, 0, division.bits ) );

						return;

					}

				}

				put ( first, k.binary ( op::SUB, whole, k.binary ( op::MUL, a, c, size, SIGNED ), size ) );

				return;

			}

			int32_t product = k.binary ( op::MUL, a, c, size, SIGNED );

			if ( kind == a64::MNEG )
				product = k.make ( op::NEG, size, product );
			else if ( kind == a64::MADD && ins.count >= 4 )
				product = k.binary ( op::ADD, product, source ( ins, 3, size ), size );

			put ( first, product );
			return;

		}

		case a64::SMULL:
		case a64::UMULL:
		case a64::SMADDL:
		case a64::UMADDL:
		case a64::SMSUBL:
		case a64::UMSUBL:
		case a64::SMNEGL:
		case a64::UMNEGL: {

			if ( ins.count < 3 )
				break;

			bool sign = kind == a64::SMULL || kind == a64::SMADDL || kind == a64::SMSUBL || kind == a64::SMNEGL;
			uint8_t bits = sign ? SIGNED : UNSIGNED;
			int32_t a = source ( ins, 1, 4 );
			int32_t c = source ( ins, 2, 4 );
			const expr& y = k.exprs [ static_cast < size_t > ( c ) ];
			int32_t right = y.kind == op::CONST ? k.constant ( sign ? static_cast < int64_t > ( static_cast < int32_t > ( y.value ) ) : static_cast < int64_t > ( static_cast < uint32_t > ( y.value ) ), 8 ) : k.cast ( c, 8, bits );
			int32_t product = k.binary ( op::MUL, k.cast ( a, 8, bits ), right, 8, bits );

			if ( kind == a64::SMNEGL || kind == a64::UMNEGL )
				product = k.make ( op::NEG, 8, product );
			else if ( ( kind == a64::SMADDL || kind == a64::UMADDL ) && ins.count >= 4 )
				product = k.binary ( op::ADD, product, source ( ins, 3, 8 ), 8 );
			else if ( ( kind == a64::SMSUBL || kind == a64::UMSUBL ) && ins.count >= 4 )
				product = k.binary ( op::SUB, source ( ins, 3, 8 ), product, 8 );

			put ( first, product );
			return;

		}

		case a64::SMULH:
		case a64::UMULH:

			if ( ins.count < 3 )
				break;

			put ( first, intrinsic ( kind == a64::UMULH ? I_UMULH : I_MULH, 8, source ( ins, 1, 8 ), source ( ins, 2, 8 ) ) );
			return;

		case a64::UDIV:
		case a64::SDIV:

			if ( ins.count < 3 )
				break;

			put ( first, k.binary ( op::DIV, source ( ins, 1, size ), source ( ins, 2, size ), size, kind == a64::SDIV ? SIGNED : UNSIGNED ) );
			return;

		case a64::CSEL:
		case a64::CSINC:
		case a64::CSINV:
		case a64::CSNEG:
		case a64::CSET:
		case a64::CSETM:
		case a64::CINC:
		case a64::CINV:
		case a64::CNEG:

			if ( !general )
				break;

			select ( ins, kind );
			return;

		case a64::CCMP:
		case a64::CCMN:
			conditional_compare ( ins, kind );
			return;

		case a64::CLZ:
		case a64::CLS:
		case a64::RBIT:
		case a64::REV:
		case a64::REV16:
		case a64::REV32:
		case a64::CTZ:
		case a64::CNT:
		case a64::ABS: {

			if ( !general || ins.count < 2 )
				break;

			int32_t value = source ( ins, 1, size );
			int32_t id = I_CLZ;

			switch ( kind ) {

				case a64::CLS: id = I_CLS; break;
				case a64::RBIT: id = I_RBIT; break;
				case a64::REV: id = size == 8 ? I_BSWAP64 : I_BSWAP32; break;
				case a64::REV16: id = I_REV16; break;
				case a64::REV32: id = I_REV32; break;
				case a64::CTZ: id = I_TZCNT; break;
				case a64::CNT: id = I_POPCNT; break;
				case a64::ABS: id = size == 8 ? I_LLABS : I_ABS; break;
				default: break;

			}

			put ( first, intrinsic ( id, size, value ) );
			return;

		}

		case a64::LOAD:
		case a64::STORE: {

			a64_access access;

			if ( !a64_memory ( ins, access ) )
				break;

			memory_op ( ins, access );
			return;

		}

		case a64::FMOV:
		case a64::FADD:
		case a64::FSUB:
		case a64::FMUL:
		case a64::FDIV:
		case a64::FNMUL:
		case a64::FNEG:
		case a64::FABS:
		case a64::FSQRT:
		case a64::FMADD:
		case a64::FMSUB:
		case a64::FNMADD:
		case a64::FNMSUB:
		case a64::FMAX:
		case a64::FMIN:
		case a64::FMAXNM:
		case a64::FMINNM:
		case a64::FCVT:
		case a64::SCVTF:
		case a64::UCVTF:
		case a64::FCVTZS:
		case a64::FCVTZU:
		case a64::FCVTAS:
		case a64::FCVTAU:
		case a64::FCVTMS:
		case a64::FCVTMU:
		case a64::FCVTPS:
		case a64::FCVTPU:
		case a64::FCVTNS:
		case a64::FCVTNU:
		case a64::FRINTM:
		case a64::FRINTP:
		case a64::FRINTZ:
		case a64::FRINTA:
		case a64::FRINTN:
		case a64::FRINTX:
		case a64::FRINTI:
		case a64::FCMP:
		case a64::FCMPE:
		case a64::FCCMP:
		case a64::FCCMPE:
		case a64::FCSEL:
			floating ( ins, kind );
			return;

		case a64::MOVI:

			if ( ins.count >= 2 && ins.operands [ 1 ].type == arm64::kind::IMM && ins.operands [ 1 ].value == 0 ) {

				if ( first.type == arm64::kind::REG && first.size == arm64::bank::D )
					put ( first, k.make ( op::REAL, 8, -1, -1, 0, FLOATING ) );
				else
					put ( first, k.constant ( 0, 16 ) );

				return;

			}

			if ( ins.count == 2 && ins.operands [ 1 ].type == arm64::kind::IMM && first.type == arm64::kind::REG && first.size == arm64::bank::D ) {

				put ( first, k.constant ( ins.operands [ 1 ].value, 8 ) );

				return;

			}

			break;

		case a64::MRS:

			if ( ins.count < 2 )
				break;

			put ( first, intrinsic ( I_READ_STATUS, 8, k.constant ( ins.operands [ 1 ].value, 4 ) ) );
			return;

		case a64::MSR:

			if ( ins.count < 2 || ins.operands [ 0 ].type != arm64::kind::SYSREG )
				break;

			flush ( ~0ull );
			emit ( stmt::EXPR, -1, intrinsic ( I_WRITE_STATUS, 4, k.constant ( ins.operands [ 0 ].value, 4 ), source ( ins, 1, 8 ) ), ins.address );
			return;

		case a64::BRK:
			emit ( stmt::EXPR, -1, intrinsic ( I_BRK, 4, k.constant ( ins.count ? ins.operands [ 0 ].value : 0, 4 ) ), ins.address );
			return;

		case a64::HLT:
			emit ( stmt::EXPR, -1, intrinsic ( I_HALT, 4, -1 ), ins.address );
			return;

		case a64::UDF:
			emit ( stmt::EXPR, -1, intrinsic ( I_DEBUGBREAK, 4, -1 ), ins.address );
			return;

		case a64::SVC: {

			flush ( ~0ull );

			int32_t number = family_value ( 8 );
			const expr& held = k.exprs [ static_cast < size_t > ( number ) ];
			const syscall_entry* entry = held.kind == op::CONST && k.file && ( k.file->type == loader::format::ELF64 || k.file->type == loader::format::ELF32 ) ? arm64_syscall ( held.value ) : nullptr;

			if ( !entry ) {

				opaque ( ins, def );

				return;

			}

			int32_t made = k.make ( op::INTRINSIC, 8, -1, -1, arm64_syscall_base + held.value, 0 );
			int32_t first_arg = k.args.count ( );
			int32_t taken = entry->count < 6 ? entry->count : 6;

			for ( int32_t i = 0; i < taken; i++ )
				k.args.push ( family_value ( i ) );

			k.exprs [ static_cast < size_t > ( made ) ].first_arg = first_arg;
			k.exprs [ static_cast < size_t > ( made ) ].arg_count = taken;
			k.deepen ( made );

			if ( live_after & 1ull ) {

				regs [ 0 ] = made;
				reg_at [ 0 ] = now;
				materialize ( 0, ins.address );

			} else {

				emit ( stmt::EXPR, -1, made, ins.address );
				regs [ 0 ] = -1;

			}

			return;

		}

		default:
			break;

	}

	if ( atomic_op ( ins ) || vector_op ( ins ) )
		return;

	opaque ( ins, def );

}
