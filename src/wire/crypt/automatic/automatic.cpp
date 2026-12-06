#include "wire/crypt/automatic/automatic.h"
#include "base/strings/strings.h"

int32_t wire::covered_end ( const decryptor& state ) {

	int32_t end = -1;

	for ( const cipher_key& key : state.keys )
		end = key.last > end ? key.last : end;

	return end;

}

int32_t wire::refresh_decryptor ( decryptor& state, const base::list < message_ref >& frames ) {

	int32_t total = frames.count ( );

	for ( cipher_key& key : state.keys )
		extend_key ( key, frames, key.first );

	while ( covered_end ( state ) + 1 < total && !state.keys.empty ( ) ) {

		int32_t at = covered_end ( state ) + 1;
		int32_t newest = 0;

		for ( int32_t i = 0; i < state.keys.count ( ); i++ ) {

			if ( state.keys [ static_cast < size_t > ( i ) ].last == covered_end ( state ) )
				newest = i;

		}

		cipher_key next;

		if ( !ratchet_key ( state.keys [ static_cast < size_t > ( newest ) ], frames, at, ratchet_limit, next ) )
			break;

		extend_key ( next, frames, at );
		state.keys.push ( next );
		state.ratchets++;

	}

	return total - 1 - covered_end ( state );

}

void wire::add_recovered ( decryptor& state, const base::list < cipher_key >& found, int32_t frame_count ) {

	for ( const cipher_key& item : found ) {

		bool known = false;

		for ( const cipher_key& have : state.keys ) {

			bool same = have.kind == item.kind && have.length == item.length;

			for ( int32_t i = 0; same && i < item.length; i++ )
				same = have.bytes [ i ] == item.bytes [ i ];

			known = known || ( same && have.first == item.first );

		}

		if ( !known )
			state.keys.push ( item );

	}

	if ( state.first_recovery < 0 )
		state.first_recovery = frame_count;

	state.recoveries++;

}

void wire::format_key ( const cipher_key& key, base::writer& out ) {

	out.add ( L"key kind=" ).number ( static_cast < int32_t > ( key.kind ) ).add ( L" length=" ).number ( key.length ).add ( L" first=" ).number ( key.first ).add ( L" last=" ).number ( key.last ).add ( L" generation=" ).number ( key.generation ).add ( L" source=0x" ).hex ( key.source ).add ( L" bytes=" );

	for ( int32_t i = 0; i < key.length; i++ )
		out.hex ( key.bytes [ i ], 2 );

}

bool wire::parse_key ( const wchar_t* line, cipher_key& out ) {

	const wchar_t* at = line;

	out = cipher_key ( );

	while ( *at == L' ' )
		at++;

	if ( !base::starts_with ( at, base::text_length ( at ), L"key " ) )
		return false;

	at += 4;

	bool kind_seen = false;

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

		base::writer name;
		base::writer value;

		for ( int32_t i = 0; i < equals; i++ )
			name.add ( word [ i ] );

		for ( int32_t i = equals + 1; i < length; i++ )
			value.add ( word [ i ] );

		int64_t number = 0;
		uint64_t hex = 0;

		if ( base::same_text ( name.text ( ), L"kind" ) && base::parse_integer ( value.text ( ), number ) ) {

			out.kind = static_cast < cipher_kind > ( number );
			kind_seen = true;

		} else if ( base::same_text ( name.text ( ), L"length" ) && base::parse_integer ( value.text ( ), number ) )
			out.length = static_cast < int32_t > ( number );
		else if ( base::same_text ( name.text ( ), L"first" ) && base::parse_integer ( value.text ( ), number ) )
			out.first = static_cast < int32_t > ( number );
		else if ( base::same_text ( name.text ( ), L"last" ) && base::parse_integer ( value.text ( ), number ) )
			out.last = static_cast < int32_t > ( number );
		else if ( base::same_text ( name.text ( ), L"generation" ) && base::parse_integer ( value.text ( ), number ) )
			out.generation = static_cast < int32_t > ( number );
		else if ( base::same_text ( name.text ( ), L"source" ) && base::parse_hex ( value.text ( ), hex ) )
			out.source = hex;
		else if ( base::same_text ( name.text ( ), L"bytes" ) ) {

			const wchar_t* text = value.text ( );
			int32_t count = 0;

			for ( int32_t i = 0; text [ i ] && text [ i + 1 ] && count < key_room; i += 2 ) {

				int32_t high = base::hex_value ( text [ i ] );
				int32_t low = base::hex_value ( text [ i + 1 ] );

				if ( high < 0 || low < 0 )
					return false;

				out.bytes [ count++ ] = static_cast < uint8_t > ( high * 16 + low );

			}

		}

	}

	return kind_seen && out.length > 0 && out.length <= key_room;

}

bool wire::needs_rescan ( const decryptor& state, const base::list < message_ref >& frames ) {

	return frames.count ( ) - 1 - covered_end ( state ) >= rescan_after;

}