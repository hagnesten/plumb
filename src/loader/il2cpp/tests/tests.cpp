#include "loader/il2cpp/tests/tests.h"
#include "loader/il2cpp/binding/binding.h"
#include "loader/il2cpp/typing/typing.h"
#include "base/strings/strings.h"

void loader::il2cpp_test_metadata ( crash_bytes& out, int32_t version ) {

	static const char strings [ ] = "\0Game.dll\0Player\0Game\0Update\0Jump\0hp\0height";
	uint32_t method_size = version >= 31 ? 36 : 32;
	uint32_t strings_at = 0x100;
	uint32_t types_at = strings_at + 0x40;
	uint32_t methods_at = types_at + 88;
	uint32_t parameters_at = methods_at + method_size * 2;
	uint32_t fields_at = parameters_at + 12;
	uint32_t images_at = fields_at + 12;

	out.u32 ( 0xFAB11BAF );
	out.u32 ( version );
	out.zeros ( 0x100 - out.at ( ) );
	out.put32 ( 8 + 2 * 8, strings_at );
	out.put32 ( 12 + 2 * 8, sizeof ( strings ) );
	out.put32 ( 8 + 5 * 8, methods_at );
	out.put32 ( 12 + 5 * 8, method_size * 2 );
	out.put32 ( 8 + 10 * 8, parameters_at );
	out.put32 ( 12 + 10 * 8, 12 );
	out.put32 ( 8 + 11 * 8, fields_at );
	out.put32 ( 12 + 11 * 8, 12 );
	out.put32 ( 8 + 19 * 8, types_at );
	out.put32 ( 12 + 19 * 8, 88 );
	out.put32 ( 8 + 20 * 8, images_at );
	out.put32 ( 12 + 20 * 8, 40 );
	out.raw ( reinterpret_cast < const uint8_t* > ( strings ), sizeof ( strings ) );
	out.zeros ( types_at - out.at ( ) );
	out.u32 ( 10 );
	out.u32 ( 17 );
	out.u32 ( 3 );
	out.u32 ( 0xFFFFFFFF );
	out.u32 ( 0xFFFFFFFF );
	out.u32 ( 0xFFFFFFFF );
	out.u32 ( 0xFFFFFFFF );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.zeros ( 24 );
	out.u16 ( 2 );
	out.u16 ( 0 );
	out.u16 ( 1 );
	out.zeros ( 10 );
	out.u32 ( 0 );
	out.u32 ( 0x02000002 );

	const uint32_t names [ 2 ] = { 22, 29 };
	const uint32_t returns [ 2 ] = { 0, 1 };
	const uint32_t starts [ 2 ] = { 0xFFFFFFFF, 0 };
	const uint16_t flags [ 2 ] = { 6, 0x16 };

	for ( int32_t i = 0; i < 2; i++ ) {

		out.u32 ( names [ i ] );
		out.u32 ( 0 );
		out.u32 ( returns [ i ] );

		if ( method_size == 36 )
			out.u32 ( 0 );

		out.u32 ( starts [ i ] );
		out.u32 ( 0xFFFFFFFF );
		out.u32 ( 0x06000001 + i );
		out.u16 ( flags [ i ] );
		out.u16 ( 0 );
		out.u16 ( 0 );
		out.u16 ( static_cast < uint16_t > ( i ) );

	}

	out.u32 ( 37 );
	out.u32 ( 0x08000001 );
	out.u32 ( 2 );
	out.u32 ( 34 );
	out.u32 ( 4 );
	out.u32 ( 0x04000001 );
	out.u32 ( 1 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 1 );
	out.zeros ( 24 );

}

void loader::il2cpp_test_image ( crash_bytes& out ) {

	out.zeros ( 0x2600 );
	out.put32 ( 0x1010, 0xC3C03148 );
	out.put32 ( 0x1020, 0xC3C03148 );
	out.bytes [ 0x2000 ] = 0;

	const char* name = "Game.dll";

	for ( int32_t i = 0; name [ i ]; i++ )
		out.bytes [ 0x2001 + static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( name [ i ] );

	out.put64 ( 0x2100, 0x180002001ull );
	out.put32 ( 0x2108, 2 );
	out.put64 ( 0x2110, 0x180002200ull );
	out.put64 ( 0x2200, 0x180001010ull );
	out.put64 ( 0x2208, 0x180001020ull );

	const uint32_t bits [ 7 ] = { 0x01u << 16, 0x02u << 16, 0x0Cu << 16, 0x12u << 16, 0x08u << 16 | 1, 0x1Du << 16, 0x0Cu << 16 | 1u << 30 };

	for ( int32_t i = 0; i < 7; i++ ) {

		out.put64 ( 0x2300 + i * 8, 0x180002340ull + static_cast < uint64_t > ( i ) * 16 );
		out.put32 ( 0x2348 + i * 16, bits [ i ] );

	}

	out.put64 ( 0x2390, 0x180002380ull );
	out.put64 ( 0x2400 + 6 * 8, 7 );
	out.put64 ( 0x2400 + 7 * 8, 0x180002300ull );
	out.put64 ( 0x2400 + 10 * 8, 1 );
	out.put64 ( 0x2400 + 11 * 8, 0x180002480ull );
	out.put64 ( 0x2400 + 12 * 8, 1 );
	out.put64 ( 0x2400 + 13 * 8, 0x1800024A0ull );
	out.put64 ( 0x2480, 0x180002490ull );
	out.put32 ( 0x2490, 0x10 );
	out.put64 ( 0x24A0, 0x1800024B0ull );
	out.put32 ( 0x24B0, 0x14 );

}

int32_t loader::il2cpp_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"il2cpp";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t version = 27; version <= 31; version += 4 ) {

		crash_bytes blob;
		il2cpp_metadata m;
		il2cpp_type_view type;
		il2cpp_method_view method;
		il2cpp_parameter_view parameter;
		il2cpp_field_view field;

		il2cpp_test_metadata ( blob, version );

		bool opened = il2cpp_open ( blob.bytes.data ( ), blob.bytes.size ( ), m ) && il2cpp_type_count ( m ) == 1 && il2cpp_method_count ( m ) == 2 && il2cpp_image_count ( m ) == 1 && il2cpp_field_count ( m ) == 1 && il2cpp_parameter_count ( m ) == 1;
		bool typed = opened && il2cpp_type ( m, 0, type ) && base::same_text ( il2cpp_string ( m, type.name ), "Player" ) && base::same_text ( il2cpp_string ( m, type.space ), "Game" ) && type.method_count == 2 && type.byval == 3 && type.declaring == -1 && type.parent == -1 && type.generic == -1;
		bool method_ok = typed && il2cpp_method ( m, 1, method ) && method.token == 0x06000002 && base::same_text ( il2cpp_string ( m, method.name ), "Jump" ) && method.returns == 1 && method.parameter_start == 0 && method.parameter_count == 1 && method.flags == 0x16;
		bool parameter_ok = method_ok && il2cpp_parameter ( m, method.parameter_start, parameter ) && parameter.type == 2 && base::same_text ( il2cpp_string ( m, parameter.name ), "height" );
		bool field_ok = il2cpp_field ( m, 0, field ) && field.type == 4 && field.token == 0x04000001;

		out.check ( opened && typed && method_ok && base::same_text ( il2cpp_string ( m, il2cpp_field_name ( m, 0 ) ), "hp" ), version == 27 ? L"metadata v27 tables" : L"metadata v31 tables" );
		out.check ( parameter_ok && field_ok, version == 27 ? L"metadata v27 parameters and field types" : L"metadata v31 parameters and field types" );

	}

	crash_bytes blob;
	crash_bytes image;
	il2cpp_metadata m;
	binary file;

	il2cpp_test_metadata ( blob, 27 );
	il2cpp_open ( blob.bytes.data ( ), blob.bytes.size ( ), m );
	il2cpp_test_image ( image );
	file.data = image.bytes.data ( );
	file.size = image.bytes.size ( );
	file.type = format::PE64;
	file.arch = machine::X64;
	file.base = 0x180000000ull;

	section& head = file.sections.emplace ( );

	head.type = kind::HEADER;
	head.address = file.base;

	const wchar_t* names [ 2 ] = { L".text", L".rdata" };

	for ( int32_t i = 0; i < 2; i++ ) {

		section& made = file.sections.emplace ( );

		base::copy_text ( names [ i ], made.name, 32 );
		made.address = file.base + 0x1000 + static_cast < uint64_t > ( i ) * 0x1000;
		made.offset = 0x1000 + static_cast < uint64_t > ( i ) * 0x1000;
		made.size = i ? 0x600 : 0x1000;
		made.raw = made.size;
		made.read = true;
		made.execute = i == 0;
		made.type = i ? kind::CONSTANT : kind::CODE;

	}

	base::list < il2cpp_module > modules;
	base::list < il2cpp_named > named;
	il2cpp_typing t;

	t.file = &file;
	t.m = &m;
	t.width = 8;

	out.check ( il2cpp_find_modules ( file, m, modules ) == 1 && modules [ 0 ].count == 2 && modules [ 0 ].pointers == 0x180002200ull, L"code gen module found from the image name" );
	out.check ( il2cpp_collect ( t, modules, named ) == 2 && named [ 0 ].address == 0x180001010ull && base::same_text ( named [ 0 ].name.get ( ), L"Player__Update" ) && base::same_text ( named [ 1 ].name.get ( ), L"Player__Jump" ) && named [ 1 ].definition == 0 && named [ 1 ].method == 1, L"methods named by token" );

	base::writer shape;

	out.check ( il2cpp_prototype ( t, 0, 1, shape ) && base::same_text ( shape.text ( ), L"intptr_t Player__Jump(intptr_t height, const MethodInfo* method)" ), L"untyped prototype keeps names and MethodInfo" );
	out.check ( il2cpp_find_registration ( file, m, t.registration ) && t.registration.address == 0x180002400ull && t.registration.type_count == 7 && t.registration.field_offsets == 0x180002480ull && t.registration.sizes == 0x1800024A0ull, L"metadata registration found from the definition counts" );

	il2cpp_type_ref type;
	base::writer text;
	bool mapped = true;
	const wchar_t* expected [ 7 ] = { L"void", L"bool", L"float", L"Game_Player_o*", L"int32_t", L"System_Int32_array*", L"float*" };

	for ( int32_t i = 0; i < 7; i++ ) {

		text.clear ( );
		mapped = mapped && il2cpp_type_at ( t, i, type ) && il2cpp_c_type ( t, type, text, 0 ) && base::same_text ( text.text ( ), expected [ i ] );

	}

	out.check ( mapped, L"Il2CppType records map to C types" );

	shape.clear ( );
	out.check ( il2cpp_prototype ( t, 0, 0, shape ) && base::same_text ( shape.text ( ), L"void Player__Update(Game_Player_o* __this, const MethodInfo* method)" ), L"instance prototype with typed this" );
	shape.clear ( );
	out.check ( il2cpp_prototype ( t, 0, 1, shape ) && base::same_text ( shape.text ( ), L"bool Player__Jump(float height, const MethodInfo* method)" ), L"static prototype with parameter names and types" );

	base::list < declared_record > records;

	out.check ( il2cpp_records ( t, records ) == 1 && base::same_text ( records [ 0 ].name.get ( ), L"Game_Player_o" ) && records [ 0 ].size == 0x14 && records [ 0 ].fields.count ( ) == 3 && base::same_text ( records [ 0 ].fields [ 0 ].name.get ( ), L"klass" ) && records [ 0 ].fields [ 2 ].offset == 0x10 && records [ 0 ].fields [ 2 ].size == 4 && base::same_text ( records [ 0 ].fields [ 2 ].name.get ( ), L"hp" ) && base::same_text ( records [ 0 ].fields [ 2 ].type.get ( ), L"int32_t" ), L"class structure from field offsets" );

	text.clear ( );
	il2cpp_identifier ( "<Start>b__0", text );
	text.add ( L" " );
	il2cpp_identifier ( ".ctor", text );
	out.check ( base::same_text ( text.text ( ), L"_Start_b__0 _ctor" ), L"C# names become C identifiers" );

	out.check ( il2cpp_bind ( file, m, L"global-metadata.dat" ) == 2 && file.prototypes.count ( ) == 2 && file.prototypes [ 1 ].address == 0x180001020ull && file.records.count ( ) == 1 && file.functions.count ( ) == 2, L"binding adds names, prototypes and structures" );

	blob.bytes [ 0 ] = 0;
	out.check ( !il2cpp_open ( blob.bytes.data ( ), blob.bytes.size ( ), m ), L"bad sanity value" );

	file.data = nullptr;
	file.size = 0;
	out.finish ( );

	return out.failures;

}