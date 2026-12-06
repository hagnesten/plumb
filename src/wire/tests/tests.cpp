#ifdef PLUMB_HARNESS

#include "wire/tests/tests.h"
#include "wire/decode/guess/guess.h"
#include "wire/decode/protobuf/protobuf.h"
#include "wire/decode/msgpack/msgpack.h"
#include "wire/decode/cbor/cbor.h"
#include "wire/decode/bson/bson.h"
#include "wire/decode/http/http.h"
#include "wire/decode/websocket/websocket.h"
#include "wire/decode/framing/framing.h"
#include "wire/protocol/protocol.h"
#include "wire/schema/descriptors/descriptors.h"
#include "wire/schema/printer/printer.h"
#include "wire/capture/diff/diff.h"
#include "wire/capture/store/store.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/bytes/bytes.h"
#include "platform/files/files.h"
#include "debugger/wire/stub/stub.h"
#include "debugger/events/writes/writes.h"
#include "x86/decoder/decoder.h"

void wire::proto_builder::varint ( uint64_t value ) {

	do {

		uint8_t part = static_cast < uint8_t > ( value & 0x7F );

		value >>= 7;
		bytes.push ( static_cast < uint8_t > ( part | ( value ? 0x80 : 0 ) ) );

	} while ( value );

}

void wire::proto_builder::tag ( int32_t field, int32_t kind ) {

	varint ( static_cast < uint64_t > ( field ) << 3 | static_cast < uint64_t > ( kind ) );

}

void wire::proto_builder::number ( int32_t field, uint64_t value ) {

	tag ( field, 0 );
	varint ( value );

}

void wire::proto_builder::text ( int32_t field, const char* value ) {

	int32_t length = base::text_length ( value );

	tag ( field, 2 );
	varint ( static_cast < uint64_t > ( length ) );

	for ( int32_t i = 0; i < length; i++ )
		bytes.push ( static_cast < uint8_t > ( value [ i ] ) );

}

void wire::proto_builder::nested ( int32_t field, const proto_builder& inner ) {

	tag ( field, 2 );
	varint ( static_cast < uint64_t > ( inner.bytes.count ( ) ) );

	for ( uint8_t b : inner.bytes )
		bytes.push ( b );

}

int32_t wire::wire_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"wire fail " ).add ( what ).add ( L"\n" );

	};

	auto has = [ ] ( const decoded& tree, const wchar_t* label, const wchar_t* value ) {

		for ( const node& item : tree.nodes ) {

			if ( base::same_text ( item.label.get ( ), label ) && ( !value || base::same_text ( item.value.get ( ), value ) ) )
				return true;

		}

		return false;

	};

	auto bytes_of = [ ] ( const char* text, base::list < uint8_t >& out ) {

		out.clear ( );

		for ( int32_t i = 0; text [ i ]; i++ )
			out.push ( static_cast < uint8_t > ( text [ i ] ) );

	};

	decode_options automatic;

	{

		const uint8_t message [ ] = { 0x08, 0x96, 0x01, 0x12, 0x07, 't', 'e', 's', 't', 'i', 'n', 'g', 0x1A, 0x02, 0x08, 0x2A, 0x25, 0x00, 0x00, 0x60, 0x40 };
		decoded tree;

		verify ( decode_protobuf ( message, sizeof ( message ), nullptr, -1, tree ), L"protobuf parses" );
		verify ( has ( tree, L"field 1", L"150" ) && has ( tree, L"field 2", L"\"testing\"" ), L"protobuf varint and string" );
		verify ( has ( tree, L"field 3", L"message, 2 bytes" ) && tree.nodes.count ( ) >= 4 && tree.nodes [ 3 ].depth == 1 && base::same_text ( tree.nodes [ 3 ].value.get ( ), L"42" ), L"protobuf nested message" );
		verify ( has ( tree, L"field 4", L"0x40600000  float 3.5000" ), L"protobuf fixed32 shows a float" );

		decoded picked;

		decode_any ( message, sizeof ( message ), automatic, picked );
		verify ( picked.kind == format::PROTOBUF, L"guess picks protobuf" );

	}

	proto_schema schema;

	{

		proto_builder name_field;
		proto_builder id_field;
		proto_builder email_field;
		proto_builder kind_field;
		proto_builder person;
		proto_builder value_a;
		proto_builder value_b;
		proto_builder kind_enum;
		proto_builder method;
		proto_builder service;
		proto_builder file;

		name_field.text ( 1, "name" );
		name_field.number ( 3, 1 );
		name_field.number ( 4, 1 );
		name_field.number ( 5, 9 );
		id_field.text ( 1, "id" );
		id_field.number ( 3, 2 );
		id_field.number ( 4, 1 );
		id_field.number ( 5, 5 );
		email_field.text ( 1, "email" );
		email_field.number ( 3, 3 );
		email_field.number ( 4, 3 );
		email_field.number ( 5, 9 );
		kind_field.text ( 1, "kind" );
		kind_field.number ( 3, 4 );
		kind_field.number ( 4, 1 );
		kind_field.number ( 5, 14 );
		kind_field.text ( 6, ".demo.Kind" );
		person.text ( 1, "Person" );
		person.nested ( 2, name_field );
		person.nested ( 2, id_field );
		person.nested ( 2, email_field );
		person.nested ( 2, kind_field );
		value_a.text ( 1, "A" );
		value_a.number ( 2, 0 );
		value_b.text ( 1, "B" );
		value_b.number ( 2, 1 );
		kind_enum.text ( 1, "Kind" );
		kind_enum.nested ( 2, value_a );
		kind_enum.nested ( 2, value_b );
		method.text ( 1, "Find" );
		method.text ( 2, ".demo.Person" );
		method.text ( 3, ".demo.Person" );
		service.text ( 1, "People" );
		service.nested ( 2, method );
		file.text ( 1, "demo/demo.proto" );
		file.text ( 2, "demo" );
		file.nested ( 4, person );
		file.nested ( 5, kind_enum );
		file.nested ( 6, service );
		file.text ( 12, "proto3" );

		base::list < uint8_t > image;

		for ( int32_t i = 0; i < 64; i++ )
			image.push ( static_cast < uint8_t > ( i * 37 ) );

		for ( uint8_t b : file.bytes )
			image.push ( b );

		image.push ( 0x00 );
		image.push ( 0xFF );
		image.push ( 0x13 );

		verify ( find_descriptors ( image.data ( ), static_cast < uint64_t > ( image.count ( ) ), schema ) == 1 && schema.files.count ( ) == 1 && schema.files [ 0 ].offset == 64 && schema.files [ 0 ].size == static_cast < uint64_t > ( file.bytes.count ( ) ), L"embedded descriptor found" );
		verify ( schema.messages.count ( ) == 1 && schema.enums.count ( ) == 1 && schema.services.count ( ) == 1 && find_message ( schema, L".demo.Person" ) == 0, L"descriptor contents" );

		base::text proto;

		write_proto ( schema, 0, proto );
		verify ( base::same_text ( proto.get ( ), L"syntax = \"proto3\";\n\npackage demo;\n\nmessage Person {\n  string name = 1;\n  int32 id = 2;\n  repeated string email = 3;\n  Kind kind = 4;\n}\n\nenum Kind {\n  A = 0;\n  B = 1;\n}\n\nservice People {\n  rpc Find (Person) returns (Person);\n}\n" ), L".proto rebuilt from the descriptor" );

		proto_builder bob;

		bob.text ( 1, "bob" );
		bob.number ( 2, 7 );
		bob.text ( 3, "bob@example.com" );
		bob.number ( 4, 1 );

		decoded named;
		decode_options typed;

		typed.schema = &schema;
		verify ( decode_as ( format::PROTOBUF, bob.bytes.data ( ), bob.bytes.count ( ), typed, named ), L"typed protobuf parses" );
		verify ( has ( named, L"message", L"demo.Person" ) && has ( named, L"name (1)", L"\"bob\"" ) && has ( named, L"id (2)", L"7" ) && has ( named, L"kind (4)", L"B (1)" ), L"schema names fields and enum values" );

	}

	{

		const uint8_t pack [ ] = { 0x82, 0xA1, 'a', 0x01, 0xA1, 'b', 0x92, 0xC3, 0xA1, 'x' };
		decoded tree;

		verify ( decode_msgpack ( pack, sizeof ( pack ), tree ) && has ( tree, L"root", L"map, 2 entries" ) && has ( tree, L"\"a\"", L"1" ) && has ( tree, L"[0]", L"true" ) && has ( tree, L"[1]", L"\"x\"" ), L"msgpack map and array" );

		decoded picked;

		decode_any ( pack, sizeof ( pack ), automatic, picked );
		verify ( picked.kind == format::MSGPACK, L"guess picks msgpack" );

		const uint8_t broken [ ] = { 0x82, 0xA1, 'a', 0x01 };

		verify ( !decode_msgpack ( broken, sizeof ( broken ), tree ), L"msgpack refuses a short map" );

	}

	{

		const uint8_t item [ ] = { 0xA2, 0x61, 'a', 0x01, 0x61, 'b', 0x82, 0xF5, 0x61, 'x' };
		const uint8_t endless [ ] = { 0x9F, 0x01, 0x39, 0x01, 0xF3, 0xF9, 0x3C, 0x00, 0xFF };
		decoded tree;

		verify ( decode_cbor ( item, sizeof ( item ), tree ) && has ( tree, L"root", L"map, 2 entries" ) && has ( tree, L"\"a\"", L"1" ) && has ( tree, L"[0]", L"true" ), L"cbor map and array" );
		verify ( decode_cbor ( endless, sizeof ( endless ), tree ) && has ( tree, L"[1]", L"-500" ) && has ( tree, L"[2]", L"1.0000" ), L"cbor open array, negative and half float" );

	}

	{

		const uint8_t document [ ] = { 0x16, 0, 0, 0, 0x02, 'h', 'e', 'l', 'l', 'o', 0, 0x06, 0, 0, 0, 'w', 'o', 'r', 'l', 'd', 0, 0 };
		decoded tree;

		verify ( decode_bson ( document, sizeof ( document ), tree ) && has ( tree, L"root", L"document, 1 field" ) && has ( tree, L"hello", L"\"world\"" ), L"bson document" );

		decoded picked;

		decode_any ( document, sizeof ( document ), automatic, picked );
		verify ( picked.kind == format::BSON, L"guess picks bson" );

	}

	{

		base::list < uint8_t > request;
		decoded tree;

		bytes_of ( "POST /api/items HTTP/1.1\r\nHost: example.test\r\nContent-Type: application/json\r\nContent-Length: 8\r\n\r\n{\"a\":12}", request );
		decode_any ( request.data ( ), request.count ( ), automatic, tree );
		verify ( tree.kind == format::HTTP && has ( tree, L"request", L"POST /api/items HTTP/1.1" ) && has ( tree, L"Host", L"example.test" ) && has ( tree, L"body", L"8 bytes, JSON" ) && has ( tree, L"a", L"12" ), L"http request with a json body" );

		bytes_of ( "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n4\r\nWiki\r\n5\r\npedia\r\n0\r\n\r\n", request );
		decode_any ( request.data ( ), request.count ( ), automatic, tree );
		verify ( tree.kind == format::HTTP && has ( tree, L"body", L"9 bytes, chunked, Text" ) && has ( tree, L"line 1", L"Wikipedia" ), L"http chunked response" );

	}

	{

		const uint8_t frame [ ] = { 0x81, 0x85, 0x37, 0xFA, 0x21, 0x3D, 0x7F, 0x9F, 0x4D, 0x51, 0x58 };
		const uint8_t two [ ] = { 0x82, 0x03, 0xA1, 'k', 0x05, 0x89, 0x00 };
		decoded tree;

		verify ( decode_websocket ( frame, sizeof ( frame ), automatic, tree ) && has ( tree, L"frame 1", L"text, masked, 5 bytes" ) && has ( tree, L"line 1", L"Hello" ), L"websocket masked text frame" );
		verify ( decode_websocket ( two, sizeof ( two ), automatic, tree ) && has ( tree, L"frame 1", L"binary, 3 bytes" ) && has ( tree, L"frame 2", L"ping, 0 bytes" ), L"websocket binary and ping" );

		decoded picked;

		decode_any ( frame, sizeof ( frame ), automatic, picked );
		verify ( picked.kind == format::WEBSOCKET, L"guess picks websocket" );

	}

	{

		const uint8_t framed [ ] = { 0, 0, 0, 5, 'h', 'e', 'l', 'l', 'o', 0, 0, 0, 5, 'w', 'o', 'r', 'l', 'd' };
		decoded tree;

		verify ( decode_framed ( framed, sizeof ( framed ), automatic, tree ) && has ( tree, L"framing", L"32-bit big-endian length" ) && has ( tree, L"frame 2", L"5 bytes, Text" ), L"length-prefixed frames" );

		decoded picked;

		decode_any ( framed, sizeof ( framed ), automatic, picked );
		verify ( picked.kind == format::FRAMED, L"guess picks framing" );

		base::list < uint8_t > words;

		bytes_of ( "hello there, plain words\n", words );
		decode_any ( words.data ( ), words.count ( ), automatic, picked );
		verify ( picked.kind == format::TEXT, L"guess keeps plain text as text" );

	}

	{

		capture session;
		static const uint8_t opcodes [ 12 ] = { 2, 3, 2, 4, 2, 3, 2, 4, 2, 3, 2, 4 };

		for ( int32_t i = 0; i < 12; i++ ) {

			packet& item = session.packets.emplace ( );
			int32_t payload = opcodes [ i ] == 2 ? 12 : ( opcodes [ i ] == 3 ? 4 + i : 8 );
			int32_t total = 5 + payload;

			item.serial = i;
			item.outgoing = true;
			item.socket = 0x1A4;
			item.depth = 3;
			item.stack [ 0 ] = 0x7FF000001000;
			item.stack [ 1 ] = 0xA000;
			item.stack [ 2 ] = 0xB000 + opcodes [ i ] * 0x10;

			item.bytes.push ( static_cast < uint8_t > ( total ) );
			item.bytes.push ( 0 );
			item.bytes.push ( 0 );
			item.bytes.push ( 0 );
			item.bytes.push ( static_cast < uint8_t > ( total ) );
			item.bytes.push ( 0 );
			item.bytes.push ( opcodes [ i ] );
			item.bytes.push ( static_cast < uint8_t > ( 100 + i ) );
			item.bytes.push ( 0 );

			for ( int32_t k = 0; k < payload; k++ )
				item.bytes.push ( static_cast < uint8_t > ( 0x40 + k ) );

			item.bytes [ 0 ] = static_cast < uint8_t > ( total );

		}

		protocol_report found;

		verify ( analyze_protocol ( session, true, 0x9000, 0x10000, found ), L"protocol analysis runs" );
		verify ( found.framed && found.framing == prefix::U32_LITTLE && found.messages == 12, L"protocol finds the 32-bit length framing" );
		verify ( found.length.found && found.length.offset == 0 && found.length.size == 2 && !found.length.big && found.length.inclusive, L"protocol finds the length field" );
		verify ( found.sequence.found && found.sequence.offset == 3 && found.sequence.size == 2 && !found.sequence.big, L"protocol finds the sequence field" );
		verify ( found.opcode.found && found.opcode.offset == 2 && found.opcode.size == 1, L"protocol finds the opcode field" );
		verify ( found.types.count ( ) == 3 && found.types [ 0 ].opcode == 2 && found.types [ 0 ].count == 6 && found.types [ 1 ].opcode == 3 && found.types [ 1 ].count == 3 && found.types [ 2 ].opcode == 4 && found.types [ 2 ].count == 3, L"protocol groups messages by opcode" );
		verify ( found.types [ 0 ].min_size == 17 && found.types [ 0 ].max_size == 17 && found.types [ 1 ].min_size < found.types [ 1 ].max_size, L"protocol records the size range of each type" );
		verify ( found.types [ 0 ].senders.count ( ) == 1 && found.types [ 0 ].senders [ 0 ].address == 0xA000 && found.types [ 0 ].origins.count ( ) == 1 && found.types [ 0 ].origins [ 0 ].address == 0xB020 && found.types [ 2 ].origins [ 0 ].address == 0xB040, L"protocol maps each type to the code that sent it" );

		base::list < uint8_t > made;
		const uint8_t body [ 17 ] = { 17, 0, 2, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };

		verify ( build_message ( found, 4, body, 17, 300, made ) && made.count ( ) == 21 && made [ 0 ] == 17 && made [ 4 ] == 17 && made [ 6 ] == 4 && made [ 7 ] == 44 && made [ 8 ] == 1, L"protocol builds a message with a new opcode and sequence" );

	}

	{

		capture left;
		capture right;
		const uint8_t greeting [ ] = { 'h', 'i', '!', '!' };

		for ( int32_t i = 0; i < 4; i++ ) {

			packet& a = left.packets.emplace ( );

			a.serial = i;
			a.call = i & 1 ? api::RECV : api::SEND;
			a.outgoing = !( i & 1 );

			for ( uint8_t b : greeting )
				a.bytes.push ( b );

			a.bytes.push ( static_cast < uint8_t > ( i ) );

		}

		for ( int32_t i = 0; i < 4; i++ ) {

			if ( i == 2 )
				continue;

			packet copy;

			copy.serial = left.packets [ static_cast < size_t > ( i ) ].serial;
			copy.call = left.packets [ static_cast < size_t > ( i ) ].call;
			copy.outgoing = left.packets [ static_cast < size_t > ( i ) ].outgoing;
			copy.bytes = left.packets [ static_cast < size_t > ( i ) ].bytes;

			if ( i == 3 )
				copy.bytes [ 4 ] = 0x99;

			right.packets.push ( base::move ( copy ) );

		}

		base::list < packet_pair > pairs;

		align_captures ( left, right, pairs );

		bool shape = pairs.count ( ) == 4 && pairs [ 0 ].left == 0 && pairs [ 0 ].right == 0 && !pairs [ 0 ].changed && pairs [ 2 ].left == 2 && pairs [ 2 ].right < 0 && pairs [ 3 ].left == 3 && pairs [ 3 ].right == 2 && pairs [ 3 ].changed == 1;

		verify ( shape, L"captures align and show the changed byte" );

		left.name.set ( L"session one" );
		left.packets [ 0 ].stack [ 0 ] = 0x140001234;
		left.packets [ 0 ].depth = 1;
		left.packets [ 0 ].writers.push ( 0x140005678 );
		left.packets [ 0 ].places.emplace ( ).set ( L"game.exe+1234 net::send_login" );
		left.packets [ 0 ].sources.emplace ( ).set ( L"net.cpp:40" );
		left.packets [ 1 ].time = 1.25;

		base::list < char > blob;
		capture back;

		serialize_capture ( left, blob );
		verify ( parse_capture ( blob.data ( ), blob.count ( ), back ) && back.packets.count ( ) == 4 && back.packets [ 0 ].stack [ 0 ] == 0x140001234 && back.packets [ 0 ].writers.count ( ) == 1 && back.packets [ 0 ].places.count ( ) == 1 && base::same_text ( back.packets [ 0 ].places [ 0 ].get ( ), L"game.exe+1234 net::send_login" ) && base::same_text ( back.packets [ 0 ].sources [ 0 ].get ( ), L"net.cpp:40" ) && back.packets [ 1 ].time == 1.25 && back.packets [ 1 ].call == api::RECV && base::same_text ( back.name.get ( ), L"session one" ), L"capture save and load" );

		base::writer path;

		path.add ( L"wire_selftest.wire" );
		verify ( save_capture ( left, path.text ( ) ) && load_capture ( path.text ( ), back ) && back.packets.count ( ) == 4 && back.packets [ 1 ].time == 1.25, L"capture file round trip" );
		platform::remove_file ( path.text ( ) );

		blob.pop ( );
		verify ( !parse_capture ( blob.data ( ), blob.count ( ), back ), L"truncated capture is refused" );

		base::list < char > text;

		export_text ( left, text );
		text.push ( 0 );
		verify ( base::find_text ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), "68 69 21 21 00" ) >= 0, L"text export has a hex dump" );

		export_json ( left, text );
		text.push ( 0 );
		verify ( base::find_text ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), "\"bytes\":\"6869212100\"" ) >= 0, L"json export has the bytes" );

	}

	{

		base::list < uint8_t > stub;
		x86::instruction ins;
		int32_t at = 0;
		int32_t calls = 0;
		bool returned = false;

		debugger::build_send_stub ( true, true, 4, 0x7FF812345670ull, 0x2DC, 0x1A0000100ull, 9, stub );

		while ( at < stub.count ( ) && x86::decode ( stub.data ( ) + at, stub.count ( ) - at, static_cast < uint64_t > ( at ), true, ins ) && ins.valid ( ) ) {

			calls += ins.control == x86::flow::CALL ? 1 : 0;
			returned = ins.control == x86::flow::RETURN;
			at += ins.length;

		}

		verify ( at == stub.count ( ) && calls == 1 && returned && stub [ 6 ] == 0xDC && stub [ 7 ] == 0x02, L"64-bit resend stub decodes to one call and a return" );

		debugger::build_send_stub ( false, false, 3, 0x6A001000, 0x55, 0x20000, 7, stub );
		at = 0;
		calls = 0;

		while ( at < stub.count ( ) && x86::decode ( stub.data ( ) + at, stub.count ( ) - at, static_cast < uint64_t > ( at ), false, ins ) && ins.valid ( ) ) {

			calls += ins.control == x86::flow::CALL ? 1 : 0;
			returned = ins.control == x86::flow::RETURN;
			at += ins.length;

		}

		verify ( at == stub.count ( ) && calls == 1 && returned && stub [ stub.count ( ) - 4 ] == 0x0C, L"32-bit cdecl stub cleans its arguments" );
		verify ( debugger::replay_api ( wire::api::WSA_RECV ) == wire::api::SEND && debugger::replay_api ( wire::api::SSL_READ ) == wire::api::SSL_WRITE && debugger::replay_api ( wire::api::ENCRYPT ) == wire::api::COUNT, L"resend picks the sending call" );

		uint64_t registers [ 18 ] = { };
		const uint8_t store [ ] = { 0x88, 0x14, 0x08 };
		const uint8_t vector [ ] = { 0x0F, 0x11, 0x44, 0x24, 0x20 };
		const uint8_t string [ ] = { 0xF3, 0xAA };
		const uint8_t load [ ] = { 0x8B, 0x01 };
		uint64_t address = 0;
		int32_t size = 0;

		registers [ 0 ] = 0x1000;
		registers [ 1 ] = 0x22;
		registers [ 4 ] = 0x5000;
		registers [ 7 ] = 0x9000;

		verify ( x86::decode ( store, 3, 0x400000, true, ins ) && debugger::write_target ( registers, ins, true, address, size ) && address == 0x1022 && size == 1, L"byte store writes base plus index" );
		verify ( x86::decode ( vector, 5, 0x400000, true, ins ) && debugger::write_target ( registers, ins, true, address, size ) && address == 0x5020 && size == 16, L"vector store writes sixteen bytes" );
		verify ( x86::decode ( string, 2, 0x400000, true, ins ) && debugger::write_target ( registers, ins, true, address, size ) && address == 0x9000 && size == 1, L"rep stosb writes at rdi" );
		verify ( x86::decode ( load, 2, 0x400000, true, ins ) && !debugger::write_target ( registers, ins, true, address, size ), L"a load writes nothing" );

		debugger::clear_writes ( );
		debugger::note_write ( 0x7000, 4, 0x401234 );
		debugger::note_write ( 0x7002, 1, 0x405678 );
		verify ( debugger::writer_of ( 0x7000 ) == 0x401234 && debugger::writer_of ( 0x7002 ) == 0x405678 && debugger::writer_of ( 0x7003 ) == 0x401234 && !debugger::writer_of ( 0x7004 ), L"last writer per byte" );
		debugger::clear_writes ( );

	}

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"wire: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}

#endif