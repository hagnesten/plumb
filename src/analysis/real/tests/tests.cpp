#include "analysis/real/tests/tests.h"
#include "analysis/real/lookup/lookup.h"
#include "loader/dos/detect/detect.h"
#include "loader/dos/tests/tests.h"
#include "x86/decoder/decoder.h"
#include "base/strings/strings.h"

const uint8_t analysis::real_test_code [ ] = {
	0xB8, 0x20, 0x10, 0x8E, 0xD8, 0x8E, 0xC0, 0xA1, 0x04, 0x00, 0xA3, 0x06, 0x00, 0xBB, 0x10, 0x00,
	0x8A, 0x47, 0x02, 0xBE, 0x20, 0x00, 0xAC, 0xBF, 0x30, 0x00, 0xAA, 0xB4, 0x09, 0xBA, 0x40, 0x00,
	0xCD, 0x21, 0xBD, 0x10, 0x00, 0x8A, 0x46, 0x04, 0x26, 0xA0, 0x08, 0x00, 0x0E, 0x1F, 0xBA, 0x80,
	0x00, 0xB8, 0x60, 0x25, 0xCD, 0x21, 0xB8, 0x20, 0x10, 0x8E, 0xD8, 0x8B, 0x1E, 0x0A, 0x00, 0x83,
	0xFB, 0x03, 0x77, 0x1C, 0xD1, 0xE3, 0x2E, 0xFF, 0xA7, 0x50, 0x00, 0x90, 0x90, 0x90, 0x90, 0x90,
	0x60, 0x00, 0x62, 0x00, 0x64, 0x00, 0x66, 0x00, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0xEB, 0x0E, 0xEB, 0x0C, 0xEB, 0x0A, 0xEB, 0x08, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0x8B, 0x1E, 0x0C, 0x00, 0x83, 0xE3, 0x01, 0xD1, 0xE3, 0xD1, 0xE3, 0x2E, 0xFF, 0xAF, 0xA0, 0x00,
	0xCF, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0xB0, 0x00, 0x00, 0x10, 0xB8, 0x00, 0x00, 0x10, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0xB8, 0x00, 0x4C, 0xCD, 0x21, 0x90, 0x90, 0x90, 0xB8, 0x01, 0x4C, 0xCD, 0x21, 0x90, 0x90, 0x90,
	0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0x55, 0x8B, 0xEC, 0x5D, 0xC3, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
	0x55, 0x8B, 0xEC, 0x5D, 0xCB, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90,
};

const int32_t analysis::real_test_code_size = static_cast < int32_t > ( sizeof ( real_test_code ) );

const uint8_t analysis::real_test_data [ ] = { 0x00, 0x00, 0x00, 0x00, 0x34, 0x12, 0x00, 0x00, 0x11, 0x22 };

const int32_t analysis::real_test_data_size = static_cast < int32_t > ( sizeof ( real_test_data ) );

const uint8_t analysis::real_test_pointers [ ] = { 0xE0, 0x00, 0x00, 0x00, 0xF0, 0x00, 0x00, 0x10 };

const int32_t analysis::real_test_pointers_size = static_cast < int32_t > ( sizeof ( real_test_pointers ) );

const uint8_t analysis::real_test_wrap_tail [ ] = { 0xB8, 0x34 };

const uint8_t analysis::real_test_wrap_head [ ] = { 0x12, 0xB8, 0x00, 0x4C, 0xCD, 0x21 };

const analysis::real_test_ref analysis::real_test_refs [ ] = {
	{ 0x10204, 0x10007, ref::READ },
	{ 0x10206, 0x1000A, ref::WRITE },
	{ 0x10212, 0x10010, ref::READ },
	{ 0x10220, 0x10016, ref::READ },
	{ 0x10230, 0x1001A, ref::WRITE },
	{ 0x10240, 0x10020, ref::ADDRESS },
	{ 0x10314, 0x10025, ref::READ },
	{ 0x10208, 0x10028, ref::READ },
	{ 0x10080, 0x10034, ref::ADDRESS },
	{ 0x1020A, 0x1003B, ref::READ },
	{ 0x10060, 0x10046, ref::TABLE },
	{ 0x10066, 0x10046, ref::TABLE },
	{ 0x100B0, 0x1007B, ref::TABLE },
	{ 0x100B8, 0x1007B, ref::TABLE },
	{ 0x100F0, 0x10254, ref::POINTER },
};

const int32_t analysis::real_test_ref_count = static_cast < int32_t > ( sizeof ( real_test_refs ) / sizeof ( real_test_refs [ 0 ] ) );

bool analysis::real_test_names::name ( uint64_t address, bool code, wchar_t* out, int32_t room ) {

	if ( address != named )
		return false;

	base::copy_text ( label, out, room );

	return true;

}

bool analysis::real_test_names::linear ( const x86::instruction& ins, const x86::operand& item, uint64_t& out ) {

	if ( item.type != x86::kind::MEM || item.base != x86::NONE || item.index != x86::NONE )
		return false;

	out = static_cast < uint64_t > ( data_segment ) * 16 + ( static_cast < uint64_t > ( item.value ) & 0xFFFF );

	return true;

}

void analysis::real_test_put ( base::list < uint8_t >& image, uint64_t at, const uint8_t* bytes, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		image [ static_cast < size_t > ( at + static_cast < uint64_t > ( i ) ) ] = bytes [ i ];

}

void analysis::real_test_mz ( base::list < uint8_t >& out, uint64_t image_size, uint16_t ip, uint16_t ss ) {

	uint64_t total = 0x20 + image_size;
	uint8_t header [ 0x20 ] = { };

	out.clear ( );
	out.resize ( static_cast < size_t > ( total ) );
	header [ 0 ] = 'M';
	header [ 1 ] = 'Z';
	header [ 2 ] = static_cast < uint8_t > ( total % 512 );
	header [ 3 ] = static_cast < uint8_t > ( ( total % 512 ) >> 8 );
	header [ 4 ] = static_cast < uint8_t > ( ( total + 511 ) / 512 );
	header [ 5 ] = static_cast < uint8_t > ( ( ( total + 511 ) / 512 ) >> 8 );
	header [ 8 ] = 2;
	header [ 10 ] = 0x10;
	header [ 12 ] = 0xFF;
	header [ 13 ] = 0xFF;
	header [ 14 ] = static_cast < uint8_t > ( ss );
	header [ 15 ] = static_cast < uint8_t > ( ss >> 8 );
	header [ 16 ] = 0x00;
	header [ 17 ] = 0x01;
	header [ 20 ] = static_cast < uint8_t > ( ip );
	header [ 21 ] = static_cast < uint8_t > ( ip >> 8 );
	header [ 24 ] = 0x1C;
	real_test_put ( out, 0, header, 0x20 );

}

void analysis::real_test_program ( base::list < uint8_t >& out ) {

	real_test_mz ( out, 0x320, 0, 0x30 );
	real_test_put ( out, 0x20, real_test_code, real_test_code_size );
	real_test_put ( out, 0x220, real_test_data, real_test_data_size );

	const uint8_t text [ ] = { 'H', 'i', '$' };

	real_test_put ( out, 0x260, text, 3 );
	real_test_put ( out, 0x270, real_test_pointers, real_test_pointers_size );

}

void analysis::real_test_wrapping ( base::list < uint8_t >& out ) {

	real_test_mz ( out, 0x10000, 0xFFFE, 0x0F00 );

	for ( uint64_t i = 0x20; i < out.size ( ); i++ )
		out [ static_cast < size_t > ( i ) ] = 0x90;

	real_test_put ( out, 0x20 + 0xFFFE, real_test_wrap_tail, 2 );
	real_test_put ( out, 0x20, real_test_wrap_head, 6 );

}

bool analysis::real_test_load ( loader::binary& file, database& db, const base::list < uint8_t >& bytes, const wchar_t* name ) {

	loader::dos_view ( file, bytes.data ( ), bytes.size ( ), name );

	return loader::dos_parse ( file ) && db.build ( file, nullptr ) && db.sixteen;

}

bool analysis::real_test_has_ref ( const database& db, uint64_t target, uint64_t source, ref type ) {

	int32_t first = 0;
	int32_t count = 0;

	db.refs_to ( target, first, count );

	for ( int32_t i = 0; i < count; i++ ) {

		const xref& item = db.refs [ static_cast < size_t > ( first + i ) ];

		if ( db.ref_source ( item ) == source && item.type == type )
			return true;

	}

	return false;

}

bool analysis::real_test_text ( const x86::instruction& ins, x86::symbolizer* names, const wchar_t* wanted ) {

	wchar_t text [ 160 ];

	x86::format_text ( ins, text, 160, names, 0 );

	return real_test_contains ( text, wanted );

}

bool analysis::real_test_contains ( const wchar_t* text, const wchar_t* wanted ) {

	for ( int32_t start = 0; text [ start ]; start++ ) {

		int32_t i = 0;

		while ( wanted [ i ] && text [ start + i ] == wanted [ i ] )
			i++;

		if ( !wanted [ i ] )
			return true;

	}

	return false;

}

bool analysis::real_test_decode_at ( const uint8_t* bytes, int32_t count, uint64_t address, uint64_t segment_base, uint64_t target ) {

	x86::instruction ins;

	if ( !x86::decode ( bytes, static_cast < size_t > ( count ), address, x86::mode::M16, segment_base, ins ) )
		return false;

	return ins.target ( ) == target;

}

int32_t analysis::real_self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t passed = 0;
	int32_t used = 0;
	base::writer line;

	auto check = [ & ] ( bool ok, const wchar_t* name ) {

		if ( ok ) {

			passed++;

			return;

		}

		failures++;
		line.add ( L"FAIL real mode " ).add ( name ).add ( L"\n" );

	};

	x86::prepare ( );

	{

		const uint8_t short_jump [ ] = { 0xEB, 0x05 };
		const uint8_t near_jump [ ] = { 0xE9, 0x10, 0x00 };
		const uint8_t back_jump [ ] = { 0xEB, 0xF0 };
		const uint8_t wide_jump [ ] = { 0x66, 0xE9, 0x00, 0x00, 0x01, 0x00 };
		const uint8_t call_near [ ] = { 0xE8, 0x00, 0x80 };
		x86::instruction plain;

		check ( real_test_decode_at ( short_jump, 2, 0x1FFFE, 0x10000, 0x10005 ), L"wrap short jump forward" );
		check ( real_test_decode_at ( short_jump, 2, 0x2000E, 0x10010, 0x10015 ), L"wrap short jump in unaligned segment" );
		check ( real_test_decode_at ( near_jump, 3, 0x1FFF8, 0x10000, 0x1000B ), L"wrap near jump" );
		check ( real_test_decode_at ( back_jump, 2, 0x10002, 0x10000, 0x1FFF4 ), L"wrap backward jump" );
		check ( real_test_decode_at ( back_jump, 2, 0x10102, 0x10000, 0x100F4 ), L"plain backward jump" );
		check ( real_test_decode_at ( wide_jump, 6, 0x10000, 0x10000, 0x20006 ), L"32-bit displacement does not wrap at 64K" );
		check ( real_test_decode_at ( call_near, 3, 0x18000, 0x10000, 0x10003 ), L"wrap near call" );
		check ( x86::decode ( short_jump, 2, 0x1FFFE, x86::mode::M16, plain ) && plain.target ( ) == 0x10005, L"old overload wraps in its own block" );
		check ( x86::decode ( short_jump, 2, 0x1FFFE, x86::mode::M32, plain ) && plain.target ( ) == 0x20005, L"32-bit decode unchanged" );

	}

	base::list < uint8_t > bytes;
	loader::binary file;
	database db;

	real_test_program ( bytes );

	bool loaded = real_test_load ( file, db, bytes, L"REALTEST.EXE" );

	check ( loaded, L"program loads and analyzes" );

	if ( loaded ) {

		for ( int32_t i = 0; i < real_test_ref_count; i++ ) {

			const real_test_ref& item = real_test_refs [ i ];
			base::writer name;

			name.add ( L"ref " ).hex ( item.source ).add ( L" -> " ).hex ( item.target );
			check ( real_test_has_ref ( db, item.target, item.source, item.type ), name.text ( ) );

		}

		const real_regs* entry = real_regs_at ( db, 0x10000 );
		const real_regs* later = real_regs_at ( db, 0x10007 );
		const real_regs* swapped = real_regs_at ( db, 0x1002E );
		uint16_t value = 0;

		check ( entry && real_segment_value ( *entry, x86::DS, value ) && value == 0x0FF0, L"mz entry ds is the psp" );
		check ( entry && real_segment_value ( *entry, x86::ES, value ) && value == 0x0FF0, L"mz entry es is the psp" );
		check ( entry && real_segment_value ( *entry, x86::SS, value ) && value == 0x1030, L"mz entry ss from the header" );
		check ( entry && real_segment_value ( *entry, x86::CS, value ) && value == 0x1000, L"mz entry cs" );
		check ( later && real_segment_value ( *later, x86::DS, value ) && value == 0x1020, L"ds tracked through mov" );
		check ( swapped && real_segment_value ( *swapped, x86::DS, value ) && value == 0x1000, L"ds tracked through push cs / pop ds" );
		check ( db.function_starting ( 0x10080 ) >= 0, L"int 21h/25h handler becomes a function" );
		check ( db.function_starting ( 0x100E0 ) >= 0, L"near pointer scan finds a function" );
		check ( db.function_starting ( 0x100F0 ) >= 0, L"far pointer scan finds a function" );
		check ( db.is_start ( 0x10062 ) && db.is_start ( 0x10064 ) && db.is_start ( 0x10066 ), L"near table cases decoded" );
		check ( db.is_start ( 0x100B0 ) && db.is_start ( 0x100B8 ), L"far table cases decoded" );

		int32_t near_table = db.table_for_jump ( 0x10046 );
		int32_t far_table = db.table_for_jump ( 0x1007B );

		check ( near_table >= 0 && db.tables [ static_cast < size_t > ( near_table ) ].count == 4 && db.tables [ static_cast < size_t > ( near_table ) ].table == 0x10050, L"near jump table bounded by cmp/ja" );
		check ( far_table >= 0 && db.tables [ static_cast < size_t > ( far_table ) ].count == 2 && db.tables [ static_cast < size_t > ( far_table ) ].type == table_kind::SEGMENT_RELATIVE, L"far jump table bounded by and mask" );

		uint64_t target = 0;

		if ( near_table >= 0 )
			check ( table_entry ( file, db.tables [ static_cast < size_t > ( near_table ) ], 3, target ) && target == 0x10066, L"near table entry is cs-relative" );

		if ( far_table >= 0 )
			check ( table_entry ( file, db.tables [ static_cast < size_t > ( far_table ) ], 1, target ) && target == 0x100B8, L"far table entry is seg:off" );

		x86::instruction ins;
		real_test_names names;
		uint64_t linear = 0;

		names.data_segment = 0x1020;
		names.named = 0x10204;
		names.label = L"word_10204";

		check ( db.decode ( 0x10007, ins ) && real_test_text ( ins, &names, L"[word_10204]" ), L"printer names a ds-relative operand" );
		check ( db.decode ( 0x10007, ins ) && real_operand ( db, ins, ins.operands [ 1 ], true, linear ) && linear == 0x10204, L"lookup resolves a ds-relative operand" );
		check ( db.decode ( 0x10010, ins ) && real_operand ( db, ins, ins.operands [ 1 ], true, linear ) && linear == 0x10212, L"lookup resolves a based operand" );
		check ( db.decode ( 0x10025, ins ) && real_operand ( db, ins, ins.operands [ 1 ], true, linear ) && linear == 0x10314, L"lookup resolves bp through ss" );
		check ( db.decode ( 0x10028, ins ) && real_operand ( db, ins, ins.operands [ 1 ], true, linear ) && linear == 0x10208, L"lookup honors the es override" );
		check ( real_cs_base ( db, 0x10046 ) == 0x10000, L"cs base from tracked state" );

		names.named = 0x99999;
		check ( db.decode ( 0x10007, ins ) && real_test_text ( ins, &names, L"[4]" ), L"printer keeps the offset when there is no name" );

	}

	{

		const uint8_t far_call [ ] = { 0x9A, 0x00, 0x00, 0x02, 0x10 };
		x86::instruction ins;
		real_test_names names;

		names.named = 0x10020;
		names.label = L"far_routine";

		bool decoded = x86::decode ( far_call, 5, 0x10000, x86::mode::M16, 0x10000, ins );

		check ( decoded && real_test_text ( ins, &names, L"far far_routine" ), L"far pointer operand printed as a name" );

		names.named = 0;
		check ( decoded && real_test_text ( ins, &names, L"far 0x1002:0" ), L"far pointer operand printed as seg:off" );
		check ( decoded && real_test_text ( ins, nullptr, L"far 0x1002:0" ), L"far pointer without names unchanged" );

	}

	{

		base::list < uint8_t > wrap;
		loader::binary wrapped;
		database wrapped_db;

		real_test_wrapping ( wrap );

		bool ready = real_test_load ( wrapped, wrapped_db, wrap, L"WRAP.EXE" );
		x86::instruction ins;

		check ( ready, L"wrapping program loads" );
		check ( ready && wrapped_db.decode ( 0x1FFFE, ins ) && ins.length == 3 && ins.operands [ 1 ].value == 0x1234, L"instruction wraps past ffff" );
		check ( ready && real_next ( ins, 0x10000 ) == 0x10001, L"next instruction wraps to offset 1" );

		uint64_t tail = 0;
		x86::instruction direct;

		check ( ready && wrapped.offset_of ( 0x1FFFE, tail ) && real_decode ( wrapped, wrapped.data + tail, 2, 0x1FFFE, 0x10000, direct ) && direct.length == 3 && direct.operands [ 1 ].value == 0x1234, L"real_decode joins the segment start" );
		check ( ready && wrapped_db.is_start ( 0x10001 ) && wrapped_db.is_start ( 0x10004 ), L"walk continues after the wrap" );

	}

	{

		loader::binary com;
		real_regs regs;
		uint16_t value = 0;

		loader::dos_view ( com, loader::dos_com_sample, static_cast < uint64_t > ( loader::dos_com_sample_size ), L"HI.COM" );

		bool parsed = loader::dos_parse ( com );

		real_initial ( com, com.entry, true, nullptr, regs );
		check ( parsed && real_segment_value ( regs, x86::DS, value ) && value == 0x1000 && real_segment_value ( regs, x86::SS, value ) && value == 0x1000, L"com starts with every segment at the load segment" );

	}

	line.add ( L"real mode: " ).number ( passed ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	for ( const wchar_t* at = line.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}
