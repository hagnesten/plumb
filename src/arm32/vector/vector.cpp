#include "arm32/vector/vector.h"

uint32_t arm32::double_register ( uint32_t code, int32_t low, int32_t high ) {

	return ( bits ( code, high, 1 ) << 4 ) | bits ( code, low, 4 );

}

uint32_t arm32::single_register ( uint32_t code, int32_t low, int32_t high ) {

	return ( bits ( code, low, 4 ) << 1 ) | bits ( code, high, 1 );

}

void arm32::add_vfp ( draft& d, bool wide, uint32_t code, int32_t low, int32_t high ) {

	if ( wide )
		add_fp ( d, bank::D, double_register ( code, low, high ) );
	else
		add_fp ( d, bank::S, single_register ( code, low, high ) );

}

bool arm32::add_neon ( draft& d, uint32_t number, bool quad ) {

	if ( quad ) {

		if ( number & 1 )
			return false;

		add_fp ( d, bank::Q, number >> 1 );

		return true;

	}

	add_fp ( d, bank::D, number );

	return true;

}

bool arm32::vector_arm ( draft& d, uint32_t code ) {

	if ( bits ( code, 25, 3 ) == 6 )
		return bits ( code, 21, 7 ) == 0x62 ? vfp_long ( d, code ) : vfp_memory ( d, code );

	if ( bits ( code, 24, 4 ) == 14 )
		return bits ( code, 4, 1 ) ? vfp_transfer ( d, code ) : vfp_data ( d, code );

	return false;

}

bool arm32::vector_extra ( draft& d, uint32_t code ) {

	static const char* const selects [ 4 ] = { "vseleq", "vselvs", "vselge", "vselgt" };
	static const char* const rounds [ 4 ] = { "vrinta", "vrintn", "vrintp", "vrintm" };
	static const char* const converts [ 4 ] = { "vcvta", "vcvtn", "vcvtp", "vcvtm" };

	bool wide = bits ( code, 8, 1 ) != 0;
	uint32_t size = wide ? 64 : 32;

	if ( bits ( code, 24, 4 ) != 14 || bits ( code, 4, 1 ) )
		return false;

	if ( !bits ( code, 23, 1 ) ) {

		if ( bits ( code, 6, 1 ) )
			return false;

		set_name ( d, selects [ bits ( code, 20, 2 ) ] );

	} else if ( !bits ( code, 20, 2 ) ) {

		set_name ( d, bits ( code, 6, 1 ) ? "vminnm" : "vmaxnm" );

	} else if ( bits ( code, 18, 4 ) == 14 && bits ( code, 6, 2 ) == 1 ) {

		set_name ( d, rounds [ bits ( code, 16, 2 ) ] );
		set_type ( d, 'f', size );
		add_vfp ( d, wide, code, 12, 22 );
		add_vfp ( d, wide, code, 0, 5 );

		return true;

	} else if ( bits ( code, 18, 4 ) == 15 && bits ( code, 6, 1 ) ) {

		set_name ( d, converts [ bits ( code, 16, 2 ) ] );
		set_type ( d, bits ( code, 7, 1 ) ? 's' : 'u', 32 );
		append_type ( d, 'f', size );
		add_vfp ( d, false, code, 12, 22 );
		add_vfp ( d, wide, code, 0, 5 );

		return true;

	} else
		return false;

	set_type ( d, 'f', size );
	add_vfp ( d, wide, code, 12, 22 );
	add_vfp ( d, wide, code, 16, 7 );
	add_vfp ( d, wide, code, 0, 5 );

	return true;

}

bool arm32::vfp_data ( draft& d, uint32_t code ) {

	static const char* const names [ 7 ] [ 2 ] = {
		{ "vmla", "vmls" },
		{ "vnmls", "vnmla" },
		{ "vmul", "vnmul" },
		{ "vadd", "vsub" },
		{ "vdiv", nullptr },
		{ "vfnms", "vfnma" },
		{ "vfma", "vfms" },
	};

	bool wide = bits ( code, 8, 1 ) != 0;
	uint32_t opc1 = ( bits ( code, 23, 1 ) << 2 ) | bits ( code, 20, 2 );
	uint32_t op = bits ( code, 6, 1 );

	if ( opc1 == 7 )
		return vfp_other ( d, code );

	if ( !names [ opc1 ] [ op ] )
		return false;

	set_name ( d, names [ opc1 ] [ op ] );
	set_type ( d, 'f', wide ? 64 : 32 );
	add_vfp ( d, wide, code, 12, 22 );
	add_vfp ( d, wide, code, 16, 7 );
	add_vfp ( d, wide, code, 0, 5 );

	return true;

}

bool arm32::vfp_other ( draft& d, uint32_t code ) {

	bool wide = bits ( code, 8, 1 ) != 0;
	uint32_t size = wide ? 64 : 32;
	uint32_t opc2 = bits ( code, 16, 4 );
	uint32_t opc3 = bits ( code, 6, 2 );
	bool top = bits ( code, 7, 1 ) != 0;

	auto unary = [ & ] ( const char* name ) {

		set_name ( d, name );
		set_type ( d, 'f', size );
		add_vfp ( d, wide, code, 12, 22 );
		add_vfp ( d, wide, code, 0, 5 );

		return true;

	};

	if ( !( opc3 & 1 ) ) {

		if ( bits ( code, 4, 4 ) )
			return false;

		set_name ( d, "vmov" );
		set_type ( d, 'f', size );
		add_vfp ( d, wide, code, 12, 22 );
		add_float ( d, ( bits ( code, 16, 4 ) << 4 ) | bits ( code, 0, 4 ) );

		return true;

	}

	switch ( opc2 ) {

		case 0:
			return unary ( opc3 == 1 ? "vmov" : "vabs" );

		case 1:
			return unary ( opc3 == 1 ? "vneg" : "vsqrt" );

		case 2:
		case 3: {

			bool to_half = opc2 & 1;

			set_name ( d, top ? "vcvtt" : "vcvtb" );

			if ( to_half ) {

				set_suffix ( d, wide ? ".f16.f64" : ".f16.f32" );
				add_vfp ( d, false, code, 12, 22 );
				add_vfp ( d, wide, code, 0, 5 );

			} else {

				set_suffix ( d, wide ? ".f64.f16" : ".f32.f16" );
				add_vfp ( d, wide, code, 12, 22 );
				add_vfp ( d, false, code, 0, 5 );

			}

			return true;

		}

		case 4:
			return unary ( top ? "vcmpe" : "vcmp" );

		case 5:

			if ( bits ( code, 0, 4 ) || bits ( code, 5, 1 ) )
				return false;

			set_name ( d, top ? "vcmpe" : "vcmp" );
			set_type ( d, 'f', size );
			add_vfp ( d, wide, code, 12, 22 );
			add_imm ( d, 0 );

			return true;

		case 7:

			if ( opc3 == 1 )
				return unary ( "vrintx" );

			set_name ( d, "vcvt" );
			set_suffix ( d, wide ? ".f32.f64" : ".f64.f32" );
			add_vfp ( d, !wide, code, 12, 22 );
			add_vfp ( d, wide, code, 0, 5 );

			return true;

		case 8:
			set_name ( d, "vcvt" );
			set_type ( d, 'f', size );
			append_type ( d, top ? 's' : 'u', 32 );
			add_vfp ( d, wide, code, 12, 22 );
			add_vfp ( d, false, code, 0, 5 );

			return true;

		case 10:
		case 11:
		case 14:
		case 15: {

			bool to_fixed = bits ( code, 18, 1 ) != 0;
			char letter = bits ( code, 16, 1 ) ? 'u' : 's';
			uint32_t fixed = top ? 32 : 16;
			int32_t fraction = static_cast < int32_t > ( fixed ) - static_cast < int32_t > ( ( bits ( code, 0, 4 ) << 1 ) | bits ( code, 5, 1 ) );

			set_name ( d, "vcvt" );

			if ( to_fixed ) {

				set_type ( d, letter, fixed );
				append_type ( d, 'f', size );

			} else {

				set_type ( d, 'f', size );
				append_type ( d, letter, fixed );

			}

			add_vfp ( d, wide, code, 12, 22 );
			add_vfp ( d, wide, code, 12, 22 );
			add_imm ( d, fraction, false );

			return true;

		}

		case 6:
			return unary ( top ? "vrintz" : "vrintr" );

		case 12:
		case 13:
			set_name ( d, top ? "vcvt" : "vcvtr" );
			set_type ( d, opc2 & 1 ? 's' : 'u', 32 );
			append_type ( d, 'f', size );
			add_vfp ( d, false, code, 12, 22 );
			add_vfp ( d, wide, code, 0, 5 );

			return true;

		default:
			return false;

	}

}

const char* arm32::vfp_system_name ( uint32_t number ) {

	static const char* const names [ 16 ] = { "fpsid", "fpscr", nullptr, nullptr, nullptr, "mvfr2", "mvfr1", "mvfr0", "fpexc", "fpinst", "fpinst2", nullptr, nullptr, nullptr, nullptr, nullptr };

	return names [ number & 15 ];

}

bool arm32::vfp_transfer ( draft& d, uint32_t code ) {

	uint32_t a = bits ( code, 21, 3 );
	bool load = bits ( code, 20, 1 ) != 0;
	bool scalar = bits ( code, 8, 1 ) != 0;
	uint32_t rt = bits ( code, 12, 4 );

	if ( !scalar ) {

		if ( a == 0 ) {

			if ( bits ( code, 5, 2 ) || bits ( code, 0, 4 ) )
				return false;

			set_name ( d, "vmov" );

			if ( load ) {

				add_reg ( d, rt );
				add_fp ( d, bank::S, single_register ( code, 16, 7 ) );

			} else {

				add_fp ( d, bank::S, single_register ( code, 16, 7 ) );
				add_reg ( d, rt );

			}

			return true;

		}

		if ( a == 7 ) {

			uint32_t number = bits ( code, 16, 4 );
			const char* text = vfp_system_name ( number );

			if ( !text )
				return false;

			if ( !load && number != 0 && number != 1 && number < 8 )
				return false;

			set_name ( d, load ? "vmrs" : "vmsr" );

			if ( load ) {

				if ( rt == 15 && number == 1 )
					add_text ( d, "apsr_nzcv" );
				else
					add_reg ( d, rt );

				add_text ( d, text );

			} else {

				add_text ( d, text );
				add_reg ( d, rt );

			}

			return true;

		}

		return false;

	}

	uint32_t opc1 = bits ( code, 21, 2 );
	uint32_t opc2 = bits ( code, 5, 2 );
	uint32_t number = double_register ( code, 16, 7 );
	uint32_t size = 0;
	uint32_t index = 0;

	if ( bits ( code, 0, 4 ) )
		return false;

	auto lane = [ & ] ( ) {

		if ( opc1 & 2 ) {

			size = 8;
			index = ( ( opc1 & 1 ) << 2 ) | opc2;

		} else if ( opc2 & 1 ) {

			size = 16;
			index = ( ( opc1 & 1 ) << 1 ) | ( opc2 >> 1 );

		} else if ( !opc2 ) {

			size = 32;
			index = opc1 & 1;

		} else
			return false;

		return true;

	};

	if ( !load ) {

		if ( !bits ( code, 23, 1 ) ) {

			if ( !lane ( ) )
				return false;

			set_name ( d, "vmov" );
			set_type ( d, 0, size );
			add_scalar ( d, number, index );
			add_reg ( d, rt );

			return true;

		}

		uint32_t form = ( bits ( code, 22, 1 ) << 1 ) | bits ( code, 5, 1 );

		if ( form == 3 || bits ( code, 6, 1 ) )
			return false;

		set_name ( d, "vdup" );
		set_type ( d, 0, form == 0 ? 32 : ( form == 1 ? 16 : 8 ) );

		if ( !add_neon ( d, number, bits ( code, 21, 1 ) != 0 ) )
			return false;

		add_reg ( d, rt );

		return true;

	}

	bool is_unsigned = bits ( code, 23, 1 ) != 0;

	if ( !lane ( ) || ( size == 32 && is_unsigned ) )
		return false;

	set_name ( d, "vmov" );
	set_type ( d, size == 32 ? 0 : ( is_unsigned ? 'u' : 's' ), size );
	add_reg ( d, rt );
	add_scalar ( d, number, index );

	return true;

}

bool arm32::vfp_long ( draft& d, uint32_t code ) {

	bool to_core = bits ( code, 20, 1 ) != 0;
	bool wide = bits ( code, 8, 1 ) != 0;
	uint32_t rt = bits ( code, 12, 4 );
	uint32_t rt2 = bits ( code, 16, 4 );

	if ( bits ( code, 6, 2 ) || !bits ( code, 4, 1 ) )
		return false;

	set_name ( d, "vmov" );

	if ( wide ) {

		uint32_t number = double_register ( code, 0, 5 );

		if ( to_core ) {

			add_reg ( d, rt );
			add_reg ( d, rt2 );
			add_fp ( d, bank::D, number );

		} else {

			add_fp ( d, bank::D, number );
			add_reg ( d, rt );
			add_reg ( d, rt2 );

		}

		return true;

	}

	uint32_t number = single_register ( code, 0, 5 );

	if ( to_core ) {

		add_reg ( d, rt );
		add_reg ( d, rt2 );
		add_fp ( d, bank::S, number );
		add_fp ( d, bank::S, number + 1 );

	} else {

		add_fp ( d, bank::S, number );
		add_fp ( d, bank::S, number + 1 );
		add_reg ( d, rt );
		add_reg ( d, rt2 );

	}

	return true;

}

bool arm32::vfp_memory ( draft& d, uint32_t code ) {

	bool p = bits ( code, 24, 1 ) != 0;
	bool up = bits ( code, 23, 1 ) != 0;
	bool w = bits ( code, 21, 1 ) != 0;
	bool load = bits ( code, 20, 1 ) != 0;
	bool wide = bits ( code, 8, 1 ) != 0;
	uint32_t rn = bits ( code, 16, 4 );
	uint32_t imm8 = bits ( code, 0, 8 );

	if ( p && !w ) {

		set_name ( d, load ? "vldr" : "vstr" );
		add_vfp ( d, wide, code, 12, 22 );

		if ( rn == 15 && load )
			add_literal ( d, up, imm8 * 4 );
		else
			add_memory ( d, rn, up, imm8 * 4, addressing::OFFSET );

		return true;

	}

	if ( p == up )
		return false;

	uint32_t first = wide ? double_register ( code, 12, 22 ) : single_register ( code, 12, 22 );
	uint32_t count = wide ? imm8 / 2 : imm8;
	bool extended = wide && ( imm8 & 1 );

	if ( extended && bits ( code, 22, 1 ) )
		return false;

	if ( !count || ( wide && count > 16 ) || first + count > 32 ) {

		if ( first + count > 32 )
			count = 32 - first;

		if ( !count )
			count = 1;

		if ( wide && count > 16 )
			count = 16;

	}

	if ( !extended && rn == 13 && w && ( ( !load && p ) || ( load && !p ) ) ) {

		set_name ( d, load ? "vpop" : "vpush" );
		add_vector_list ( d, wide ? bank::D : bank::S, first, count, 1 );

		return true;

	}

	if ( extended )
		set_name ( d, load ? ( p ? "fldmdbx" : "fldmiax" ) : ( p ? "fstmdbx" : "fstmiax" ) );
	else
		set_name ( d, load ? ( p ? "vldmdb" : "vldmia" ) : ( p ? "vstmdb" : "vstmia" ) );

	add_reg ( d, rn ).writeback = w;
	add_vector_list ( d, wide ? bank::D : bank::S, first, count, 1 );

	return true;

}

bool arm32::neon_data ( draft& d, uint32_t code ) {

	if ( !bits ( code, 23, 1 ) )
		return neon_same ( d, code );

	if ( bits ( code, 4, 1 ) ) {

		if ( !bits ( code, 19, 3 ) && !bits ( code, 7, 1 ) )
			return neon_immediate ( d, code );

		return neon_shift ( d, code );

	}

	if ( bits ( code, 20, 2 ) == 3 )
		return neon_other ( d, code );

	return bits ( code, 6, 1 ) ? neon_scalar ( d, code ) : neon_different ( d, code );

}

bool arm32::neon_same ( draft& d, uint32_t code ) {

	uint32_t a = bits ( code, 8, 4 );
	bool b = bits ( code, 4, 1 ) != 0;
	bool u = bits ( code, 24, 1 ) != 0;
	uint32_t c = bits ( code, 20, 2 );
	bool quad = bits ( code, 6, 1 ) != 0;
	uint32_t vd = double_register ( code, 12, 22 );
	uint32_t vn = double_register ( code, 16, 7 );
	uint32_t vm = double_register ( code, 0, 5 );
	uint32_t size = 8u << c;
	bool swap = false;
	const char* name = nullptr;
	char letter = u ? 'u' : 's';
	bool typed = true;
	bool pairwise = false;

	auto floating = [ & ] ( const char* text ) {

		if ( c & 1 )
			return false;

		name = text;
		letter = 'f';
		size = 32;

		return true;

	};

	switch ( a ) {

		case 0:
			name = b ? "vqadd" : "vhadd";

			if ( !b && c == 3 )
				return false;

			break;

		case 1:

			if ( !b ) {

				if ( c == 3 )
					return false;

				name = "vrhadd";

				break;

			}

			{

				static const char* const logic [ 8 ] = { "vand", "vbic", "vorr", "vorn", "veor", "vbsl", "vbit", "vbif" };

				name = logic [ ( u ? 4 : 0 ) + c ];
				typed = false;

			}

			break;

		case 2:
			name = b ? "vqsub" : "vhsub";

			if ( !b && c == 3 )
				return false;

			break;

		case 3:

			if ( c == 3 )
				return false;

			name = b ? "vcge" : "vcgt";

			break;

		case 4:
			name = b ? "vqshl" : "vshl";
			swap = true;

			break;

		case 5:
			name = b ? "vqrshl" : "vrshl";
			swap = true;

			break;

		case 6:

			if ( c == 3 )
				return false;

			name = b ? "vmin" : "vmax";

			break;

		case 7:

			if ( c == 3 )
				return false;

			name = b ? "vaba" : "vabd";

			break;

		case 8:

			if ( !b ) {

				name = u ? "vsub" : "vadd";
				letter = 'i';

			} else {

				if ( c == 3 )
					return false;

				name = u ? "vceq" : "vtst";
				letter = u ? 'i' : 0;

			}

			break;

		case 9:

			if ( c == 3 )
				return false;

			if ( !b ) {

				name = u ? "vmls" : "vmla";
				letter = 'i';

			} else {

				if ( u && c )
					return false;

				name = "vmul";
				letter = u ? 'p' : 'i';

			}

			break;

		case 10:

			if ( c == 3 )
				return false;

			name = b ? "vpmin" : "vpmax";
			pairwise = true;

			break;

		case 11:

			if ( !b ) {

				if ( c == 0 || c == 3 )
					return false;

				name = u ? "vqrdmulh" : "vqdmulh";
				letter = 's';

			} else {

				if ( u || c == 3 )
					return false;

				name = "vpadd";
				letter = 'i';
				pairwise = true;

			}

			break;

		case 12:

			if ( !b ) {

				static const char* const hashes [ 8 ] = { "sha1c", "sha1p", "sha1m", "sha1su0", "sha256h", "sha256h2", "sha256su1", nullptr };

				name = hashes [ ( u ? 4 : 0 ) + c ];

				if ( !name || !quad )
					return false;

				letter = 0;
				size = 32;

				break;

			}

			if ( u || !floating ( c & 2 ? "vfms" : "vfma" ) )
				return false;

			break;

		case 13:

			if ( !b ) {

				if ( !floating ( u ? ( c & 2 ? "vabd" : "vpadd" ) : ( c & 2 ? "vsub" : "vadd" ) ) )
					return false;

				pairwise = u && !( c & 2 );

			} else {

				if ( u && ( c & 2 ) )
					return false;

				if ( !floating ( u ? "vmul" : ( c & 2 ? "vmls" : "vmla" ) ) )
					return false;

			}

			break;

		case 14:

			if ( !b ) {

				if ( !u && ( c & 2 ) )
					return false;

				if ( !floating ( u ? ( c & 2 ? "vcgt" : "vcge" ) : "vceq" ) )
					return false;

			} else {

				if ( !u || !floating ( c & 2 ? "vacgt" : "vacge" ) )
					return false;

			}

			break;

		default:

			if ( !b ) {

				if ( !floating ( u ? ( c & 2 ? "vpmin" : "vpmax" ) : ( c & 2 ? "vmin" : "vmax" ) ) )
					return false;

				pairwise = u;

			} else {

				if ( !floating ( u ? ( c & 2 ? "vminnm" : "vmaxnm" ) : ( c & 2 ? "vrsqrts" : "vrecps" ) ) )
					return false;

			}

			break;

	}

	if ( pairwise && quad )
		return false;

	set_name ( d, name );

	if ( typed )
		set_type ( d, letter, size );

	if ( !add_neon ( d, vd, quad ) )
		return false;

	if ( swap )
		return add_neon ( d, vm, quad ) && add_neon ( d, vn, quad );

	return add_neon ( d, vn, quad ) && add_neon ( d, vm, quad );

}

bool arm32::neon_shift ( draft& d, uint32_t code ) {

	uint32_t imm6 = bits ( code, 16, 6 );
	bool l = bits ( code, 7, 1 ) != 0;
	uint32_t a = bits ( code, 8, 4 );
	bool u = bits ( code, 24, 1 ) != 0;
	bool quad = bits ( code, 6, 1 ) != 0;
	uint32_t vd = double_register ( code, 12, 22 );
	uint32_t vm = double_register ( code, 0, 5 );
	uint32_t size = 64;
	char letter = u ? 'u' : 's';

	if ( !l ) {

		if ( imm6 & 0x20 )
			size = 32;
		else if ( imm6 & 0x10 )
			size = 16;
		else if ( imm6 & 0x08 )
			size = 8;
		else
			return false;

	}

	uint32_t left = l ? imm6 : imm6 - size;
	uint32_t right = l ? 64 - imm6 : size * 2 - imm6;

	auto plain = [ & ] ( const char* name, char type, uint32_t amount ) {

		set_name ( d, name );
		set_type ( d, type, size );

		if ( !add_neon ( d, vd, quad ) || !add_neon ( d, vm, quad ) )
			return false;

		add_imm ( d, amount );

		return true;

	};

	auto narrow = [ & ] ( const char* name, char type ) {

		if ( l || quad || ( vm & 1 ) )
			return false;

		set_name ( d, name );
		set_type ( d, type, size * 2 );
		add_fp ( d, bank::D, vd );
		add_fp ( d, bank::Q, vm >> 1 );
		add_imm ( d, right );

		return true;

	};

	switch ( a ) {

		case 0:
			return plain ( "vshr", letter, right );

		case 1:
			return plain ( "vsra", letter, right );

		case 2:
			return plain ( "vrshr", letter, right );

		case 3:
			return plain ( "vrsra", letter, right );

		case 4:
			return u && plain ( "vsri", 0, right );

		case 5:
			return u ? plain ( "vsli", 0, left ) : plain ( "vshl", 'i', left );

		case 6:
			return u && plain ( "vqshlu", 's', left );

		case 7:
			return plain ( "vqshl", letter, left );

		case 8: {

			bool rounding = quad;

			quad = false;

			if ( u )
				return narrow ( rounding ? "vqrshrun" : "vqshrun", 's' );

			return narrow ( rounding ? "vrshrn" : "vshrn", 'i' );

		}

		case 9: {

			bool rounding = quad;

			quad = false;

			return narrow ( rounding ? "vqrshrn" : "vqshrn", letter );

		}

		case 10:

			if ( l || quad || ( vd & 1 ) )
				return false;

			set_name ( d, left ? "vshll" : "vmovl" );
			set_type ( d, letter, size );
			add_fp ( d, bank::Q, vd >> 1 );
			add_fp ( d, bank::D, vm );

			if ( left )
				add_imm ( d, left );

			return true;

		case 14:
		case 15:

			if ( l || !( imm6 & 0x20 ) )
				return false;

			set_name ( d, "vcvt" );

			if ( a == 14 ) {

				set_type ( d, 'f', 32 );
				append_type ( d, letter, 32 );

			} else {

				set_type ( d, letter, 32 );
				append_type ( d, 'f', 32 );

			}

			if ( !add_neon ( d, vd, quad ) || !add_neon ( d, vm, quad ) )
				return false;

			add_imm ( d, 64 - imm6 );

			return true;

		default:
			return false;

	}

}

bool arm32::neon_immediate ( draft& d, uint32_t code ) {

	uint32_t cmode = bits ( code, 8, 4 );
	bool op = bits ( code, 5, 1 ) != 0;
	bool quad = bits ( code, 6, 1 ) != 0;
	uint32_t imm8 = ( bits ( code, 24, 1 ) << 7 ) | ( bits ( code, 16, 3 ) << 4 ) | bits ( code, 0, 4 );
	uint32_t vd = double_register ( code, 12, 22 );
	uint64_t value = imm8;
	uint32_t size = 32;
	const char* name = "vmov";

	if ( cmode < 8 ) {

		value = static_cast < uint64_t > ( imm8 ) << ( 8 * ( cmode >> 1 ) );

		if ( cmode & 1 )
			name = op ? "vbic" : "vorr";
		else if ( op )
			name = "vmvn";

	} else if ( cmode < 12 ) {

		size = 16;
		value = static_cast < uint64_t > ( imm8 ) << ( 8 * ( ( cmode >> 1 ) & 1 ) );

		if ( cmode & 1 )
			name = op ? "vbic" : "vorr";
		else if ( op )
			name = "vmvn";

	} else if ( cmode < 14 ) {

		value = cmode == 12 ? ( ( static_cast < uint64_t > ( imm8 ) << 8 ) | 0xFF ) : ( ( static_cast < uint64_t > ( imm8 ) << 16 ) | 0xFFFF );

		if ( op )
			name = "vmvn";

	} else if ( cmode == 14 ) {

		if ( op ) {

			size = 64;
			value = 0;

			for ( uint32_t i = 0; i < 8; i++ ) {

				if ( imm8 & ( 1u << i ) )
					value |= 0xFFull << ( i * 8 );

			}

		} else
			size = 8;

	} else {

		if ( op )
			return false;

		set_name ( d, "vmov" );
		set_type ( d, 'f', 32 );

		if ( !add_neon ( d, vd, quad ) )
			return false;

		add_float ( d, imm8 );

		return true;

	}

	set_name ( d, name );
	set_type ( d, 'i', size );

	if ( !add_neon ( d, vd, quad ) )
		return false;

	add_imm ( d, static_cast < int64_t > ( value ) );

	return true;

}

bool arm32::neon_different ( draft& d, uint32_t code ) {

	uint32_t a = bits ( code, 8, 4 );
	bool u = bits ( code, 24, 1 ) != 0;
	uint32_t c = bits ( code, 20, 2 );
	uint32_t size = 8u << c;
	uint32_t vd = double_register ( code, 12, 22 );
	uint32_t vn = double_register ( code, 16, 7 );
	uint32_t vm = double_register ( code, 0, 5 );
	char letter = u ? 'u' : 's';

	auto lengthen = [ & ] ( const char* name, char type, bool wide_first ) {

		if ( ( vd & 1 ) || ( wide_first && ( vn & 1 ) ) )
			return false;

		set_name ( d, name );
		set_type ( d, type, size );
		add_fp ( d, bank::Q, vd >> 1 );

		if ( wide_first )
			add_fp ( d, bank::Q, vn >> 1 );
		else
			add_fp ( d, bank::D, vn );

		add_fp ( d, bank::D, vm );

		return true;

	};

	auto narrow = [ & ] ( const char* name ) {

		if ( ( vn & 1 ) || ( vm & 1 ) )
			return false;

		set_name ( d, name );
		set_type ( d, 'i', size * 2 );
		add_fp ( d, bank::D, vd );
		add_fp ( d, bank::Q, vn >> 1 );
		add_fp ( d, bank::Q, vm >> 1 );

		return true;

	};

	switch ( a ) {

		case 0:
			return lengthen ( "vaddl", letter, false );

		case 1:
			return lengthen ( "vaddw", letter, true );

		case 2:
			return lengthen ( "vsubl", letter, false );

		case 3:
			return lengthen ( "vsubw", letter, true );

		case 4:
			return narrow ( u ? "vraddhn" : "vaddhn" );

		case 5:
			return lengthen ( "vabal", letter, false );

		case 6:
			return narrow ( u ? "vrsubhn" : "vsubhn" );

		case 7:
			return lengthen ( "vabdl", letter, false );

		case 8:
			return lengthen ( "vmlal", letter, false );

		case 9:
			return !u && c && lengthen ( "vqdmlal", 's', false );

		case 10:
			return lengthen ( "vmlsl", letter, false );

		case 11:
			return !u && c && lengthen ( "vqdmlsl", 's', false );

		case 12:
			return lengthen ( "vmull", letter, false );

		case 13:
			return !u && c && lengthen ( "vqdmull", 's', false );

		case 14:

			if ( u || ( c != 0 && c != 2 ) )
				return false;

			size = c ? 64 : 8;

			if ( vd & 1 )
				return false;

			set_name ( d, "vmull" );
			set_type ( d, 'p', size );
			add_fp ( d, bank::Q, vd >> 1 );
			add_fp ( d, bank::D, vn );
			add_fp ( d, bank::D, vm );

			return true;

		default:
			return false;

	}

}

bool arm32::neon_scalar ( draft& d, uint32_t code ) {

	uint32_t a = bits ( code, 8, 4 );
	bool u = bits ( code, 24, 1 ) != 0;
	uint32_t c = bits ( code, 20, 2 );
	uint32_t vd = double_register ( code, 12, 22 );
	uint32_t vn = double_register ( code, 16, 7 );
	uint32_t vm = 0;
	uint32_t index = 0;
	char letter = u ? 'u' : 's';

	if ( c == 1 ) {

		vm = bits ( code, 0, 3 );
		index = ( bits ( code, 5, 1 ) << 1 ) | bits ( code, 3, 1 );

	} else if ( c == 2 ) {

		vm = bits ( code, 0, 4 );
		index = bits ( code, 5, 1 );

	} else
		return false;

	uint32_t size = 8u << c;

	auto same = [ & ] ( const char* name, char type ) {

		if ( type == 'f' && c != 2 )
			return false;

		set_name ( d, name );
		set_type ( d, type, size );

		if ( !add_neon ( d, vd, u ) || !add_neon ( d, vn, u ) )
			return false;

		add_scalar ( d, vm, index );

		return true;

	};

	auto lengthen = [ & ] ( const char* name, char type ) {

		if ( vd & 1 )
			return false;

		set_name ( d, name );
		set_type ( d, type, size );
		add_fp ( d, bank::Q, vd >> 1 );
		add_fp ( d, bank::D, vn );
		add_scalar ( d, vm, index );

		return true;

	};

	switch ( a ) {

		case 0:
			return same ( "vmla", 'i' );

		case 1:
			return same ( "vmla", 'f' );

		case 2:
			return lengthen ( "vmlal", letter );

		case 3:
			return !u && lengthen ( "vqdmlal", 's' );

		case 4:
			return same ( "vmls", 'i' );

		case 5:
			return same ( "vmls", 'f' );

		case 6:
			return lengthen ( "vmlsl", letter );

		case 7:
			return !u && lengthen ( "vqdmlsl", 's' );

		case 8:
			return same ( "vmul", 'i' );

		case 9:
			return same ( "vmul", 'f' );

		case 10:
			return lengthen ( "vmull", letter );

		case 11:
			return !u && lengthen ( "vqdmull", 's' );

		case 12:
			return same ( "vqdmulh", 's' );

		case 13:
			return same ( "vqrdmulh", 's' );

		default:
			return false;

	}

}

bool arm32::neon_other ( draft& d, uint32_t code ) {

	bool u = bits ( code, 24, 1 ) != 0;
	bool quad = bits ( code, 6, 1 ) != 0;
	uint32_t vd = double_register ( code, 12, 22 );
	uint32_t vn = double_register ( code, 16, 7 );
	uint32_t vm = double_register ( code, 0, 5 );

	if ( !u ) {

		uint32_t imm4 = bits ( code, 8, 4 );

		if ( !quad && imm4 > 7 )
			return false;

		uint32_t scale = 1;

		if ( quad && !( imm4 & 7 ) )
			scale = 8;
		else if ( !( imm4 & 3 ) )
			scale = 4;
		else if ( !( imm4 & 1 ) )
			scale = 2;

		set_name ( d, "vext" );
		set_type ( d, 0, scale * 8 );

		if ( !add_neon ( d, vd, quad ) || !add_neon ( d, vn, quad ) || !add_neon ( d, vm, quad ) )
			return false;

		add_imm ( d, imm4 / scale );

		return true;

	}

	if ( !bits ( code, 11, 1 ) )
		return neon_misc ( d, code );

	if ( bits ( code, 10, 2 ) == 2 ) {

		uint32_t length = bits ( code, 8, 2 ) + 1;

		if ( vn + length > 32 )
			return false;

		set_name ( d, bits ( code, 6, 1 ) ? "vtbx" : "vtbl" );
		set_type ( d, 0, 8 );
		add_fp ( d, bank::D, vd );
		add_vector_list ( d, bank::D, vn, length, 1 );
		add_fp ( d, bank::D, vm );

		return true;

	}

	if ( bits ( code, 7, 5 ) == 0x18 ) {

		uint32_t imm4 = bits ( code, 16, 4 );
		uint32_t size = 0;
		uint32_t index = 0;

		if ( imm4 & 1 ) {

			size = 8;
			index = imm4 >> 1;

		} else if ( imm4 & 2 ) {

			size = 16;
			index = imm4 >> 2;

		} else if ( imm4 & 4 ) {

			size = 32;
			index = imm4 >> 3;

		} else
			return false;

		set_name ( d, "vdup" );
		set_type ( d, 0, size );

		if ( !add_neon ( d, vd, quad ) )
			return false;

		add_scalar ( d, vm, index );

		return true;

	}

	return false;

}

bool arm32::neon_misc ( draft& d, uint32_t code ) {

	uint32_t c = bits ( code, 18, 2 );
	uint32_t opc1 = bits ( code, 16, 2 );
	uint32_t op = bits ( code, 7, 4 );
	bool quad = bits ( code, 6, 1 ) != 0;
	uint32_t vd = double_register ( code, 12, 22 );
	uint32_t vm = double_register ( code, 0, 5 );
	uint32_t size = 8u << c;

	auto unary = [ & ] ( const char* name, char letter, uint32_t width ) {

		set_name ( d, name );

		if ( width )
			set_type ( d, letter, width );

		return add_neon ( d, vd, quad ) && add_neon ( d, vm, quad );

	};

	switch ( opc1 ) {

		case 0:

			switch ( op ) {

				case 0:
					return c < 3 && unary ( "vrev64", 0, size );

				case 1:
					return c < 2 && unary ( "vrev32", 0, size );

				case 2:
					return c < 1 && unary ( "vrev16", 0, size );

				case 4:
				case 5:
					return c < 3 && unary ( "vpaddl", op & 1 ? 'u' : 's', size );

				case 8:
					return c < 3 && unary ( "vcls", 's', size );

				case 9:
					return c < 3 && unary ( "vclz", 'i', size );

				case 10:
					return c == 0 && unary ( "vcnt", 0, 8 );

				case 11:
					return c == 0 && unary ( "vmvn", 0, 0 );

				case 12:
				case 13:
					return c < 3 && unary ( "vpadal", op & 1 ? 'u' : 's', size );

				case 14:
					return c < 3 && unary ( "vqabs", 's', size );

				case 15:
					return c < 3 && unary ( "vqneg", 's', size );

				case 6:
				case 7: {

					static const char* const names [ 4 ] = { "aese", "aesd", "aesmc", "aesimc" };

					if ( c || ( vd & 1 ) || ( vm & 1 ) )
						return false;

					set_name ( d, names [ ( op & 1 ) * 2 + ( quad ? 1 : 0 ) ] );
					set_type ( d, 0, 8 );
					add_fp ( d, bank::Q, vd >> 1 );
					add_fp ( d, bank::Q, vm >> 1 );

					return true;

				}

				default:
					return false;

			}

		case 1: {

			if ( op == 5 && quad && c == 2 ) {

				if ( ( vd & 1 ) || ( vm & 1 ) )
					return false;

				set_name ( d, "sha1h" );
				set_type ( d, 0, 32 );
				add_fp ( d, bank::Q, vd >> 1 );
				add_fp ( d, bank::Q, vm >> 1 );

				return true;

			}

			static const char* const names [ 8 ] = { "vcgt", "vcge", "vceq", "vcle", "vclt", nullptr, "vabs", "vneg" };

			bool floating = ( op & 8 ) != 0;
			uint32_t form = op & 7;

			if ( !names [ form ] || c == 3 || ( floating && c != 2 ) )
				return false;

			char letter = floating ? 'f' : ( form == 2 ? 'i' : 's' );

			if ( !unary ( names [ form ], letter, size ) )
				return false;

			if ( form < 5 )
				add_imm ( d, 0 );

			return true;

		}

		case 2:

			if ( op >= 8 && c == 2 ) {

				static const char* const names [ 8 ] = { "vrintn", "vrintx", "vrinta", "vrintz", nullptr, "vrintm", nullptr, "vrintp" };

				return names [ op & 7 ] && unary ( names [ op & 7 ], 'f', 32 );

			}

			if ( op == 7 && c == 2 ) {

				if ( ( vd & 1 ) || ( vm & 1 ) )
					return false;

				set_name ( d, quad ? "sha256su0" : "sha1su1" );
				set_type ( d, 0, 32 );
				add_fp ( d, bank::Q, vd >> 1 );
				add_fp ( d, bank::Q, vm >> 1 );

				return true;

			}

			switch ( op ) {

				case 0:
					return c == 0 && unary ( "vswp", 0, 0 );

				case 1:
					return c < 3 && unary ( "vtrn", 0, size );

				case 2:
					return c < 3 && !( !quad && c == 2 ) && unary ( "vuzp", 0, size );

				case 3:
					return c < 3 && !( !quad && c == 2 ) && unary ( "vzip", 0, size );

				case 4:
				case 5: {

					if ( c == 3 || ( vm & 1 ) )
						return false;

					const char* name = op == 4 ? ( quad ? "vqmovun" : "vmovn" ) : "vqmovn";
					char letter = op == 4 ? ( quad ? 's' : 'i' ) : ( quad ? 'u' : 's' );

					set_name ( d, name );
					set_type ( d, letter, size * 2 );
					add_fp ( d, bank::D, vd );
					add_fp ( d, bank::Q, vm >> 1 );

					return true;

				}

				case 6:

					if ( quad || c == 3 || ( vd & 1 ) )
						return false;

					set_name ( d, "vshll" );
					set_type ( d, 'i', size );
					add_fp ( d, bank::Q, vd >> 1 );
					add_fp ( d, bank::D, vm );
					add_imm ( d, size );

					return true;

				case 12:

					if ( quad || c != 1 || ( vm & 1 ) )
						return false;

					set_name ( d, "vcvt" );
					set_suffix ( d, ".f16.f32" );
					add_fp ( d, bank::D, vd );
					add_fp ( d, bank::Q, vm >> 1 );

					return true;

				case 14:

					if ( quad || c != 1 || ( vd & 1 ) )
						return false;

					set_name ( d, "vcvt" );
					set_suffix ( d, ".f32.f16" );
					add_fp ( d, bank::Q, vd >> 1 );
					add_fp ( d, bank::D, vm );

					return true;

				default:
					return false;

			}

		default: {

			if ( c != 2 )
				return false;

			if ( op >= 12 ) {

				static const char* const types [ 4 ] = { ".f32.s32", ".f32.u32", ".s32.f32", ".u32.f32" };

				set_name ( d, "vcvt" );
				set_suffix ( d, types [ op & 3 ] );

				return add_neon ( d, vd, quad ) && add_neon ( d, vm, quad );

			}

			if ( op >= 8 ) {

				bool floating = ( op & 2 ) != 0;

				return unary ( op & 1 ? "vrsqrte" : "vrecpe", floating ? 'f' : 'u', 32 );

			}

			{

				static const char* const names [ 4 ] = { "vcvta", "vcvtn", "vcvtp", "vcvtm" };

				set_name ( d, names [ ( op >> 1 ) & 3 ] );
				set_suffix ( d, op & 1 ? ".u32.f32" : ".s32.f32" );

				return add_neon ( d, vd, quad ) && add_neon ( d, vm, quad );

			}

		}

	}

}

bool arm32::neon_memory ( draft& d, uint32_t code ) {

	bool single = bits ( code, 23, 1 ) != 0;
	bool load = bits ( code, 21, 1 ) != 0;
	uint32_t rn = bits ( code, 16, 4 );
	uint32_t vd = double_register ( code, 12, 22 );
	uint32_t rm = bits ( code, 0, 4 );
	uint32_t number = 0;
	uint32_t count = 0;
	uint32_t stride = 1;
	uint32_t size = 0;
	uint32_t align = 0;
	uint32_t lane = 0;
	bool all = false;
	bool has_lane = false;

	if ( bits ( code, 20, 1 ) )
		return false;

	if ( !single ) {

		static const uint8_t numbers [ 16 ] = { 4, 4, 1, 2, 3, 3, 1, 1, 2, 2, 1, 0, 0, 0, 0, 0 };
		static const uint8_t counts [ 16 ] = { 4, 4, 4, 4, 3, 3, 3, 1, 2, 2, 2, 0, 0, 0, 0, 0 };
		static const uint8_t strides [ 16 ] = { 1, 2, 1, 1, 1, 2, 1, 1, 1, 2, 1, 0, 0, 0, 0, 0 };

		uint32_t type = bits ( code, 8, 4 );
		uint32_t field = bits ( code, 4, 2 );

		number = numbers [ type ];
		count = counts [ type ];
		stride = strides [ type ];
		size = bits ( code, 6, 2 );

		if ( !number || ( number > 1 && size == 3 ) )
			return false;

		if ( number == 3 && ( field & 2 ) )
			return false;

		if ( ( type == 7 || type == 6 ) && ( field & 2 ) )
			return false;

		if ( ( type == 10 || type == 8 || type == 9 ) && field == 3 )
			return false;

		align = field ? 32u << field : 0;

	} else {

		size = bits ( code, 10, 2 );
		number = bits ( code, 8, 2 ) + 1;
		count = number;

		if ( size == 3 ) {

			if ( !load )
				return false;

			bool t = bits ( code, 5, 1 ) != 0;
			bool a = bits ( code, 4, 1 ) != 0;

			size = bits ( code, 6, 2 );
			all = true;

			switch ( number ) {

				case 1:

					if ( size == 3 || ( size == 0 && a ) )
						return false;

					count = t ? 2 : 1;
					align = a ? 8u << size : 0;

					break;

				case 2:

					if ( size == 3 )
						return false;

					stride = t ? 2 : 1;
					align = a ? 16u << size : 0;

					break;

				case 3:

					if ( size == 3 || a )
						return false;

					stride = t ? 2 : 1;

					break;

				default:
					stride = t ? 2 : 1;

					if ( size == 3 && !a )
						return false;

					if ( size == 3 ) {

						size = 2;
						align = a ? 128 : 0;

					} else
						align = a ? ( size == 2 ? 64 : 32u << size ) : 0;

					break;

			}

		} else {

			uint32_t field = bits ( code, 4, 4 );

			has_lane = true;
			lane = field >> ( size + 1 );

			if ( size == 1 && ( field & 2 ) )
				stride = 2;

			if ( size == 2 && ( field & 4 ) )
				stride = 2;

			switch ( number ) {

				case 1:
					stride = 1;

					if ( size == 0 && ( field & 1 ) )
						return false;

					if ( size == 1 && ( field & 2 ) )
						return false;

					if ( size == 2 && ( field & 4 ) )
						return false;

					if ( size == 1 && ( field & 1 ) )
						align = 16;

					if ( size == 2 ) {

						if ( ( field & 3 ) == 3 )
							align = 32;
						else if ( field & 3 )
							return false;

					}

					break;

				case 2:

					if ( field & 1 )
						align = 16u << size;

					if ( size == 2 && ( field & 2 ) )
						return false;

					break;

				case 3:

					if ( size == 0 && ( field & 1 ) )
						return false;

					if ( size == 1 && ( field & 1 ) )
						return false;

					if ( size == 2 && ( field & 3 ) )
						return false;

					break;

				default:

					if ( size == 2 ) {

						if ( ( field & 3 ) == 3 )
							return false;

						align = ( field & 3 ) ? 32u << ( field & 3 ) : 0;

					} else if ( field & 1 )
						align = 32u << size;

					break;

			}

		}

	}

	if ( vd + ( count - 1 ) * stride > 31 )
		return false;

	char text [ 8 ] = { 'v', load ? 'l' : 's', load ? 'd' : 't', static_cast < char > ( '0' + number ), 0 };

	set_name ( d, text );
	set_type ( d, 0, 8u << size );

	operand& list = add_vector_list ( d, bank::D, vd, count, stride );

	list.all_lanes = all;
	list.has_lane = has_lane;
	list.lane = static_cast < uint8_t > ( lane );

	operand& memory = add_memory ( d, rn, true, 0, addressing::OFFSET );

	memory.align = static_cast < uint16_t > ( align );

	if ( rm == 13 )
		memory.writeback = true;
	else if ( rm != 15 ) {

		memory.mode = addressing::POST;
		memory.has_index = true;
		memory.index = static_cast < uint8_t > ( rm );

	}

	return true;

}
