#include "inspect/der/der.h"

bool inspect::der_read ( const byte_view& view, uint64_t offset, uint64_t end, der_item& out ) {

	if ( end > view.size || offset + 2 > end )
		return false;

	uint8_t tag = view.data [ offset ];
	uint8_t first = view.data [ offset + 1 ];
	uint64_t at = offset + 2;
	uint64_t length = first;

	if ( ( tag & 0x1F ) == 0x1F )
		return false;

	if ( first & 0x80 ) {

		int32_t bytes = first & 0x7F;

		if ( !bytes || bytes > 8 || at + static_cast < uint64_t > ( bytes ) > end )
			return false;

		length = 0;

		for ( int32_t i = 0; i < bytes; i++ )
			length = ( length << 8 ) | view.data [ at++ ];

	}

	if ( length > end - at )
		return false;

	out.tag = tag;
	out.start = at;
	out.length = length;
	out.next = at + length;

	return true;

}

bool inspect::der_child ( const byte_view& view, const der_item& parent, int32_t index, der_item& out ) {

	uint64_t at = parent.start;
	uint64_t end = parent.start + parent.length;

	for ( int32_t i = 0; i <= index; i++ ) {

		if ( !der_read ( view, at, end, out ) )
			return false;

		at = out.next;

	}

	return true;

}

const inspect::oid_entry inspect::oid_table [ oid_count ] = {

	{ "\x55\x04\x03", 3, L"CN" },
	{ "\x55\x04\x06", 3, L"C" },
	{ "\x55\x04\x07", 3, L"L" },
	{ "\x55\x04\x08", 3, L"ST" },
	{ "\x55\x04\x0A", 3, L"O" },
	{ "\x55\x04\x0B", 3, L"OU" },
	{ "\x2A\x86\x48\x86\xF7\x0D\x02\x05", 8, L"MD5" },
	{ "\x2B\x0E\x03\x02\x1A", 5, L"SHA-1" },
	{ "\x60\x86\x48\x01\x65\x03\x04\x02\x01", 9, L"SHA-256" },
	{ "\x60\x86\x48\x01\x65\x03\x04\x02\x02", 9, L"SHA-384" },
	{ "\x60\x86\x48\x01\x65\x03\x04\x02\x03", 9, L"SHA-512" },
	{ "\x2A\x86\x48\x86\xF7\x0D\x01\x01\x05", 9, L"SHA-1 with RSA" },
	{ "\x2A\x86\x48\x86\xF7\x0D\x01\x01\x0B", 9, L"SHA-256 with RSA" },
	{ "\x2A\x86\x48\x86\xF7\x0D\x01\x01\x0C", 9, L"SHA-384 with RSA" },
	{ "\x2A\x86\x48\x86\xF7\x0D\x01\x01\x0D", 9, L"SHA-512 with RSA" },
	{ "\x2A\x86\x48\x86\xF7\x0D\x01\x01\x01", 9, L"RSA" },
	{ "\x2A\x86\x48\xCE\x3D\x04\x03\x02", 8, L"ECDSA with SHA-256" },
	{ "\x2A\x86\x48\xCE\x3D\x04\x03\x03", 8, L"ECDSA with SHA-384" },
	{ "\x2A\x86\x48\x86\xF7\x0D\x01\x07\x02", 9, L"signedData" },

};

bool inspect::name_wanted ( const wchar_t* name ) {

	return name && ( name [ 0 ] == L'C' || name [ 0 ] == L'O' ) && ( name [ 1 ] == 0 || name [ 1 ] == L'N' || name [ 1 ] == L'U' );

}

const wchar_t* inspect::oid_name ( const byte_view& view, const der_item& item ) {

	if ( item.tag != 0x06 )
		return nullptr;

	for ( const oid_entry& entry : oid_table ) {

		if ( static_cast < uint64_t > ( entry.size ) != item.length )
			continue;

		bool same = true;

		for ( int32_t i = 0; i < entry.size && same; i++ )
			same = view.data [ item.start + static_cast < uint64_t > ( i ) ] == static_cast < uint8_t > ( entry.bytes [ i ] );

		if ( same )
			return entry.name;

	}

	return nullptr;

}

void inspect::der_name ( const byte_view& view, const der_item& name, base::writer& out ) {

	bool any = false;
	const wchar_t* const order [ ] = { L"CN", L"O", L"OU", L"C" };

	for ( const wchar_t* wanted : order ) {

		uint64_t at = name.start;
		uint64_t end = name.start + name.length;
		der_item set;

		while ( at < end && der_read ( view, at, end, set ) ) {

			at = set.next;

			der_item pair;
			der_item oid;
			der_item value;

			if ( !der_child ( view, set, 0, pair ) || !der_child ( view, pair, 0, oid ) || !der_child ( view, pair, 1, value ) )
				continue;

			const wchar_t* label = oid_name ( view, oid );

			if ( !name_wanted ( label ) || label [ 0 ] != wanted [ 0 ] || label [ 1 ] != wanted [ 1 ] )
				continue;

			if ( any )
				out.add ( L", " );

			out.add ( label ).add ( L'=' );

			bool wide = value.tag == 0x1E;

			for ( uint64_t i = 0; i < value.length; i += wide ? 2 : 1 ) {

				uint32_t c = wide ? ( static_cast < uint32_t > ( view.data [ value.start + i ] ) << 8 ) | ( i + 1 < value.length ? view.data [ value.start + i + 1 ] : 0 ) : view.data [ value.start + i ];

				out.add ( c >= 32 && c != 127 ? static_cast < wchar_t > ( c ) : L'.' );

			}

			any = true;

		}

	}

}

void inspect::der_time ( const byte_view& view, const der_item& item, base::writer& out ) {

	if ( item.tag != 0x17 && item.tag != 0x18 )
		return;

	const uint8_t* text = view.data + item.start;
	uint64_t at = 0;

	if ( item.tag == 0x17 ) {

		if ( item.length < 12 )
			return;

		out.add ( text [ 0 ] >= '5' ? L"19" : L"20" );

	} else {

		if ( item.length < 14 )
			return;

		out.add ( static_cast < wchar_t > ( text [ 0 ] ) ).add ( static_cast < wchar_t > ( text [ 1 ] ) );
		at = 2;

	}

	const wchar_t* gaps [ ] = { L"-", L"-", L" ", L":", L":", L"" };

	for ( int32_t part = 0; part < 6; part++ ) {

		out.add ( static_cast < wchar_t > ( text [ at ] ) ).add ( static_cast < wchar_t > ( text [ at + 1 ] ) ).add ( gaps [ part ] );
		at += 2;

	}

	out.add ( L" UTC" );

}

bool inspect::read_signature ( const byte_view& view, uint64_t offset, uint64_t size, signature_info& out ) {

	der_item info;
	der_item kind;
	der_item wrapper;
	der_item signed_data;

	if ( !der_read ( view, offset, offset + size <= view.size ? offset + size : view.size, info ) || info.tag != 0x30 )
		return false;

	if ( !der_child ( view, info, 0, kind ) || !der_child ( view, info, 1, wrapper ) || wrapper.tag != 0xA0 || !der_child ( view, wrapper, 0, signed_data ) )
		return false;

	der_item digests;

	if ( der_child ( view, signed_data, 1, digests ) && digests.tag == 0x31 ) {

		der_item algorithm;
		der_item oid;

		if ( der_child ( view, digests, 0, algorithm ) && der_child ( view, algorithm, 0, oid ) ) {

			const wchar_t* name = oid_name ( view, oid );

			out.digest.set ( name ? name : L"unknown" );

		}

	}

	for ( int32_t index = 3; ; index++ ) {

		der_item part;

		if ( !der_child ( view, signed_data, index, part ) )
			break;

		if ( part.tag != 0xA0 )
			continue;

		uint64_t at = part.start;
		uint64_t end = part.start + part.length;
		der_item certificate;

		while ( at < end && der_read ( view, at, end, certificate ) ) {

			at = certificate.next;

			der_item body;

			if ( certificate.tag != 0x30 || !der_child ( view, certificate, 0, body ) )
				continue;

			int32_t first = 0;
			der_item probe;

			if ( der_child ( view, body, 0, probe ) && probe.tag == 0xA0 )
				first = 1;

			der_item serial;
			der_item algorithm;
			der_item issuer;
			der_item validity;
			der_item subject;

			if ( !der_child ( view, body, first, serial ) || !der_child ( view, body, first + 1, algorithm ) || !der_child ( view, body, first + 2, issuer ) || !der_child ( view, body, first + 3, validity ) || !der_child ( view, body, first + 4, subject ) )
				continue;

			certificate_info& entry = out.certificates.emplace ( );
			base::writer text;

			der_name ( view, subject, text );
			entry.subject.set ( text.text ( ) );
			text.clear ( );
			der_name ( view, issuer, text );
			entry.issuer.set ( text.text ( ) );
			text.clear ( );

			for ( uint64_t i = 0; i < serial.length && i < 20; i++ )
				text.hex ( view.data [ serial.start + i ], 2 );

			entry.serial.set ( text.text ( ) );
			text.clear ( );

			der_item oid;

			if ( der_child ( view, algorithm, 0, oid ) ) {

				const wchar_t* name = oid_name ( view, oid );

				entry.algorithm.set ( name ? name : L"unknown" );

			}

			der_item from;
			der_item to;

			if ( der_child ( view, validity, 0, from ) ) {

				der_time ( view, from, text );
				entry.valid_from.set ( text.text ( ) );
				text.clear ( );

			}

			if ( der_child ( view, validity, 1, to ) ) {

				der_time ( view, to, text );
				entry.valid_to.set ( text.text ( ) );

			}

		}

	}

	return true;

}
