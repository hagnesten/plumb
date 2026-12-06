#include "debugger/patches/runtime/runtime.h"
#include "base/strings/strings.h"

const wchar_t* debugger::patch_kind_name ( patch_kind kind ) {

	switch ( kind ) {

	case patch_kind::NOP:
		return L"nop";

	case patch_kind::JUMP:
		return L"jump";

	case patch_kind::INJECT:
		return L"inject";

	case patch_kind::BYTES:
		break;

	}

	return L"bytes";

}

void debugger::format_patch ( const patch_spec& spec, base::writer& out ) {

	out.add ( L"patch name=" );
	base::escape_word ( spec.name.get ( ), out );
	out.add ( L" kind=" ).add ( patch_kind_name ( spec.kind ) ).add ( L" rva=0x" ).hex ( spec.rva ).add ( L" count=" ).number ( spec.count ).add ( L" target=0x" ).hex ( spec.target_rva ).add ( L" replace=" ).number ( spec.replace ? 1 : 0 ).add ( L" enabled=" ).number ( spec.enabled ? 1 : 0 ).add ( L" original=" );

	if ( !spec.original_length )
		out.add ( L"-" );

	for ( int32_t i = 0; i < spec.original_length; i++ )
		out.hex ( spec.original [ i ], 2 );

	out.add ( L" bytes=" );

	if ( !spec.byte_count )
		out.add ( L"-" );

	for ( int32_t i = 0; i < spec.byte_count; i++ )
		out.hex ( spec.bytes [ i ], 2 );

	out.add ( L" snippet=" );
	base::escape_word ( spec.snippet.get ( ), out );

}

bool debugger::parse_patch ( const wchar_t* line, patch_spec& out ) {

	const wchar_t* at = line;

	out = patch_spec ( );

	while ( *at == L' ' )
		at++;

	if ( !base::starts_with ( at, base::text_length ( at ), L"patch " ) )
		return false;

	at += 6;

	bool kind_seen = false;
	bool rva_seen = false;

	while ( *at ) {

		while ( *at == L' ' )
			at++;

		const wchar_t* word = at;

		while ( *at && *at != L' ' )
			at++;

		int32_t length = static_cast < int32_t > ( at - word );
		int32_t equals = 0;

		while ( equals < length && word [ equals ] != L'=' )
			equals++;

		if ( equals >= length )
			continue;

		base::writer key;
		base::writer value;

		for ( int32_t i = 0; i < equals; i++ )
			key.add ( word [ i ] );

		for ( int32_t i = equals + 1; i < length; i++ )
			value.add ( word [ i ] );

		const wchar_t* text = value.text ( );
		uint64_t number = 0;

		if ( base::same_text ( key.text ( ), L"name" ) || base::same_text ( key.text ( ), L"snippet" ) ) {

			base::writer plain;

			base::unescape_word ( text, value.size ( ), plain );

			if ( base::same_text ( key.text ( ), L"name" ) )
				out.name.set ( plain.text ( ) );
			else
				out.snippet.set ( plain.text ( ) );

		} else if ( base::same_text ( key.text ( ), L"kind" ) ) {

			kind_seen = true;

			if ( base::same_text ( text, L"nop" ) )
				out.kind = patch_kind::NOP;
			else if ( base::same_text ( text, L"jump" ) )
				out.kind = patch_kind::JUMP;
			else if ( base::same_text ( text, L"inject" ) )
				out.kind = patch_kind::INJECT;
			else if ( base::same_text ( text, L"bytes" ) )
				out.kind = patch_kind::BYTES;
			else
				return false;

		} else if ( base::same_text ( key.text ( ), L"rva" ) ) {

			rva_seen = base::parse_hex ( text, number );
			out.rva = number;

		} else if ( base::same_text ( key.text ( ), L"target" ) ) {

			base::parse_hex ( text, number );
			out.target_rva = number;

		} else if ( base::same_text ( key.text ( ), L"count" ) ) {

			int64_t count = 0;

			base::parse_integer ( text, count );
			out.count = static_cast < int32_t > ( count );

		} else if ( base::same_text ( key.text ( ), L"replace" ) )
			out.replace = text [ 0 ] == L'1';
		else if ( base::same_text ( key.text ( ), L"enabled" ) )
			out.enabled = text [ 0 ] == L'1';
		else if ( base::same_text ( key.text ( ), L"original" ) || base::same_text ( key.text ( ), L"bytes" ) ) {

			bool original = base::same_text ( key.text ( ), L"original" );
			uint8_t* store = original ? out.original : out.bytes;
			int32_t count = 0;

			for ( int32_t i = 0; text [ i ] && text [ i + 1 ] && count < patch_room; i += 2 ) {

				int32_t high = base::hex_value ( text [ i ] );
				int32_t low = base::hex_value ( text [ i + 1 ] );

				if ( high < 0 || low < 0 )
					return false;

				store [ count++ ] = static_cast < uint8_t > ( high * 16 + low );

			}

			if ( original )
				out.original_length = count;
			else
				out.byte_count = count;

		}

	}

	return kind_seen && rva_seen;

}

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include "debugger/target/memory/memory.h"
#include <windows.h>

uint64_t debugger::allocate_cave ( uint64_t hint, int32_t size ) {

	if ( !process )
		return 0;

	uint64_t granularity = 0x10000;
	uint64_t start = hint & ~( granularity - 1 );

	for ( uint64_t step = 1; step < 0x7FFF0000ull / granularity; step++ ) {

		for ( int32_t side = 0; side < 2; side++ ) {

			uint64_t at = side ? start - step * granularity : start + step * granularity;

			if ( !side && at + static_cast < uint64_t > ( size ) > hint + 0x7FF00000ull )
				continue;

			if ( side && hint - at > 0x7FF00000ull )
				continue;

			void* made = VirtualAllocEx ( process, reinterpret_cast < void* > ( at ), static_cast < SIZE_T > ( size ), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE );

			if ( made )
				return reinterpret_cast < uint64_t > ( made );

		}

	}

	return 0;

}

bool debugger::apply_patch ( patch_spec& spec, uint64_t image_base, base::text& why ) {

	if ( spec.applied )
		return true;

	if ( !image_base || read ( ).state != status::PAUSED ) {

		why.set ( L"Pause the program under the debugger first." );

		return false;

	}

	uint64_t address = image_base + spec.rva;
	uint8_t code [ 64 ] = { };

	if ( !peek ( address, code, 64 ) && !peek ( address, code, 16 ) ) {

		why.set ( L"That address cannot be read in the program." );

		return false;

	}

	patch_plan plan;
	bool ok = false;

	if ( spec.kind == patch_kind::NOP )
		ok = plan_nop ( code, 64, address, spec.count, plan, why );
	else if ( spec.kind == patch_kind::JUMP )
		ok = plan_jump ( code, 64, address, image_base + spec.target_rva, plan, why );
	else if ( spec.kind == patch_kind::BYTES )
		ok = plan_bytes ( code, 64, address, spec.bytes, spec.byte_count, plan, why );
	else {

		if ( !spec.cave )
			spec.cave = allocate_cave ( address, patch_cave_size );

		if ( !spec.cave ) {

			why.set ( L"No free memory close to the code for a cave." );

			return false;

		}

		ok = plan_inject ( code, 64, address, spec.cave, spec.snippet.get ( ), spec.replace, plan, why );

	}

	if ( !ok )
		return false;

	bool same = spec.original_length <= plan.length;

	for ( int32_t i = 0; same && i < spec.original_length; i++ )
		same = spec.original [ i ] == plan.original [ i ];

	if ( spec.original_length && !same ) {

		why.set ( L"The bytes there are not the ones this patch was made for." );

		return false;

	}

	if ( plan.cave_length && !write_memory ( plan.cave_address, plan.cave, static_cast < size_t > ( plan.cave_length ) ) ) {

		why.set ( L"The cave could not be written." );

		return false;

	}

	if ( !poke ( address, plan.patched, static_cast < size_t > ( plan.length ) ) ) {

		why.set ( L"The code could not be written." );

		return false;

	}

	for ( int32_t i = 0; i < plan.length; i++ )
		spec.original [ i ] = plan.original [ i ];

	spec.original_length = plan.length;
	spec.applied = true;

	return true;

}

bool debugger::revert_patch ( patch_spec& spec, uint64_t image_base, base::text& why ) {

	if ( !spec.applied )
		return true;

	if ( !image_base || read ( ).state != status::PAUSED ) {

		why.set ( L"Pause the program under the debugger first." );

		return false;

	}

	if ( !poke ( image_base + spec.rva, spec.original, static_cast < size_t > ( spec.original_length ) ) ) {

		why.set ( L"The original bytes could not be written back." );

		return false;

	}

	spec.applied = false;

	return true;

}

#else

uint64_t debugger::allocate_cave ( uint64_t hint, int32_t size ) {

	return 0;

}

bool debugger::apply_patch ( patch_spec& spec, uint64_t image_base, base::text& why ) {

	why.set ( L"Patching a running program is only available on Windows." );

	return false;

}

bool debugger::revert_patch ( patch_spec& spec, uint64_t image_base, base::text& why ) {

	why.set ( L"Patching a running program is only available on Windows." );

	return false;

}

#endif