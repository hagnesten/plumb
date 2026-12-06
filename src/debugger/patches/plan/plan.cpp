#include "debugger/patches/plan/plan.h"
#include "x86/decoder/decoder.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t debugger::instruction_span ( const uint8_t* code, int32_t size, uint64_t address, int32_t wanted, bool& relocatable ) {

	int32_t total = 0;

	relocatable = true;

	while ( total < wanted ) {

		x86::instruction ins;
		uint64_t ignored = 0;

		if ( total >= size || !x86::decode ( code + total, static_cast < size_t > ( size - total ), address + static_cast < uint64_t > ( total ), true, ins ) || !ins.valid ( ) || ins.length == 0 )
			return -1;

		if ( ins.control != x86::flow::NONE || ins.memory_target ( ignored ) )
			relocatable = false;

		total += ins.length;

	}

	return total;

}

int32_t debugger::write_jump ( uint64_t from, uint64_t target, uint8_t* out ) {

	int64_t distance = static_cast < int64_t > ( target ) - static_cast < int64_t > ( from + 5 );

	if ( distance > 0x7FFFFFFFll || distance < -0x80000000ll )
		return 0;

	out [ 0 ] = 0xE9;

	for ( int32_t i = 0; i < 4; i++ )
		out [ 1 + i ] = static_cast < uint8_t > ( static_cast < uint64_t > ( distance ) >> ( i * 8 ) );

	return 5;

}

bool debugger::plan_nop ( const uint8_t* code, int32_t size, uint64_t address, int32_t count, patch_plan& out, base::text& why ) {

	bool relocatable = true;
	int32_t span = instruction_span ( code, size, address, count > 0 ? count : 1, relocatable );

	out = patch_plan ( );

	if ( span < 0 || span > patch_room ) {

		why.set ( L"That is not code the patcher can read." );

		return false;

	}

	out.address = address;
	out.length = span;

	for ( int32_t i = 0; i < span; i++ ) {

		out.original [ i ] = code [ i ];
		out.patched [ i ] = 0x90;

	}

	return true;

}

bool debugger::plan_jump ( const uint8_t* code, int32_t size, uint64_t address, uint64_t target, patch_plan& out, base::text& why ) {

	bool relocatable = true;
	int32_t span = instruction_span ( code, size, address, 5, relocatable );

	out = patch_plan ( );

	if ( span < 0 || span > patch_room ) {

		why.set ( L"There is not room for a jump there." );

		return false;

	}

	out.address = address;
	out.length = span;

	if ( write_jump ( address, target, out.patched ) != 5 ) {

		why.set ( L"The jump target is more than 2 GB away." );

		return false;

	}

	for ( int32_t i = 0; i < span; i++ ) {

		out.original [ i ] = code [ i ];

		if ( i >= 5 )
			out.patched [ i ] = 0x90;

	}

	return true;

}

bool debugger::plan_bytes ( const uint8_t* code, int32_t size, uint64_t address, const uint8_t* bytes, int32_t count, patch_plan& out, base::text& why ) {

	out = patch_plan ( );

	if ( count <= 0 || count > patch_room || count > size ) {

		why.set ( L"That many bytes cannot be patched at once." );

		return false;

	}

	out.address = address;
	out.length = count;

	for ( int32_t i = 0; i < count; i++ ) {

		out.original [ i ] = code [ i ];
		out.patched [ i ] = bytes [ i ];

	}

	return true;

}

int32_t debugger::assemble_snippet ( const wchar_t* text, uint64_t address, uint8_t* out, int32_t room, base::text& why ) {

	int32_t length = 0;
	const wchar_t* at = text;
	empty_names names;

	while ( *at ) {

		base::writer line;

		while ( *at && *at != L';' && *at != L'\n' )
			line.add ( *at++ );

		if ( *at )
			at++;

		const wchar_t* trimmed = line.text ( );

		while ( *trimmed == L' ' || *trimmed == L'\t' || *trimmed == L'\r' )
			trimmed++;

		if ( !*trimmed )
			continue;

		wchar_t problem [ 200 ] = { };
		int32_t made = x86::assemble ( trimmed, address + static_cast < uint64_t > ( length ), true, &names, out + length, room - length, problem, 200 );

		if ( made <= 0 ) {

			why.set ( base::writer ( ).add ( L"Could not assemble \"" ).add ( trimmed ).add ( L"\"" ).add ( problem [ 0 ] ? L": " : L"." ).add ( problem ).text ( ) );

			return -1;

		}

		length += made;

	}

	return length;

}

bool debugger::plan_inject ( const uint8_t* code, int32_t size, uint64_t address, uint64_t cave, const wchar_t* snippet, bool replace, patch_plan& out, base::text& why ) {

	bool relocatable = true;
	int32_t span = instruction_span ( code, size, address, 5, relocatable );

	out = patch_plan ( );

	if ( span < 0 || span > patch_room ) {

		why.set ( L"There is not room for a jump there." );

		return false;

	}

	if ( !replace && !relocatable ) {

		why.set ( L"The instructions there use relative addressing or branch, so they cannot be moved into the cave. Turn on Replace so the snippet stands in for them." );

		return false;

	}

	out.address = address;
	out.length = span;
	out.cave_address = cave;

	if ( write_jump ( address, cave, out.patched ) != 5 ) {

		why.set ( L"The cave is more than 2 GB from the code." );

		return false;

	}

	for ( int32_t i = 0; i < span; i++ ) {

		out.original [ i ] = code [ i ];

		if ( i >= 5 )
			out.patched [ i ] = 0x90;

	}

	int32_t made = assemble_snippet ( snippet, cave, out.cave, patch_cave_room - 5 - span, why );

	if ( made < 0 )
		return false;

	if ( made == 0 && replace ) {

		why.set ( L"The snippet is empty." );

		return false;

	}

	if ( !replace ) {

		for ( int32_t i = 0; i < span; i++ )
			out.cave [ made + i ] = code [ i ];

		made += span;

	}

	if ( write_jump ( cave + static_cast < uint64_t > ( made ), address + static_cast < uint64_t > ( span ), out.cave + made ) != 5 ) {

		why.set ( L"The cave is more than 2 GB from the code." );

		return false;

	}

	out.cave_length = made + 5;

	return true;

}