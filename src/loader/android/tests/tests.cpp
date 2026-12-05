#include "loader/android/tests/tests.h"
#include "loader/android/manifest/manifest.h"
#include "loader/android/methods/methods.h"
#include "loader/android/oat/oat.h"
#include "loader/dexcontainer/dexcontainer.h"
#include "base/strings/strings.h"

void loader::android_uleb ( crash_bytes& out, uint32_t value ) {

	do {

		uint8_t byte = value & 0x7F;

		value >>= 7;
		out.u8 ( byte | ( value ? 0x80 : 0 ) );

	} while ( value );

}

void loader::android_manifest ( crash_bytes& out, bool utf8 ) {

	static const char* const strings [ 27 ] = { "name", "versionCode", "versionName", "minSdkVersion", "targetSdkVersion", "debuggable", "package", "manifest", "uses-sdk", "uses-permission", "application", "activity", "intent-filter", "action", "category", "service", "receiver", "com.example.demo", "1.2", "android.permission.INTERNET", "android.permission.CAMERA", ".App", ".MainActivity", "android.intent.action.MAIN", "android.intent.category.LAUNCHER", "com.example.Sync", "Sync" };
	static const uint32_t ids [ 6 ] = { 0x01010003, 0x0101021B, 0x0101021C, 0x0101020C, 0x01010270, 0x0101000F };
	crash_bytes pool;
	crash_bytes text;
	base::list < uint32_t > offsets;

	for ( int32_t i = 0; i < 27; i++ ) {

		offsets.push ( text.at ( ) );

		uint32_t length = static_cast < uint32_t > ( base::text_length ( strings [ i ] ) );

		if ( utf8 ) {

			text.u8 ( length );
			text.u8 ( length );
			text.ascii ( strings [ i ], true );

		} else {

			text.u16 ( length );

			for ( uint32_t k = 0; k < length; k++ )
				text.u16 ( static_cast < uint8_t > ( strings [ i ] [ k ] ) );

			text.u16 ( 0 );

		}

	}

	text.align ( 4 );

	uint32_t starts = 28 + 27 * 4;

	pool.u16 ( 1 );
	pool.u16 ( 28 );
	pool.u32 ( starts + text.bytes.size ( ) );
	pool.u32 ( 27 );
	pool.u32 ( 0 );
	pool.u32 ( utf8 ? 0x100 : 0 );
	pool.u32 ( starts );
	pool.u32 ( 0 );

	for ( uint32_t offset : offsets )
		pool.u32 ( offset );

	pool.raw ( text.bytes.data ( ), text.bytes.size ( ) );

	crash_bytes body;

	body.u16 ( 0x180 );
	body.u16 ( 8 );
	body.u32 ( 8 + 6 * 4 );

	for ( uint32_t id : ids )
		body.u32 ( id );

	using attribute_spec = android_attribute;

	auto open = [ & ] ( uint32_t name, const attribute_spec* list, int32_t count ) {

		body.u16 ( 0x102 );
		body.u16 ( 16 );
		body.u32 ( 36 + 20 * count );
		body.u32 ( 1 );
		body.u32 ( 0xFFFFFFFF );
		body.u32 ( 0xFFFFFFFF );
		body.u32 ( name );
		body.u16 ( 20 );
		body.u16 ( 20 );
		body.u16 ( count );
		body.u16 ( 0 );
		body.u16 ( 0 );
		body.u16 ( 0 );

		for ( int32_t i = 0; i < count; i++ ) {

			body.u32 ( 0xFFFFFFFF );
			body.u32 ( list [ i ].name );
			body.u32 ( list [ i ].raw );
			body.u16 ( 8 );
			body.u8 ( 0 );
			body.u8 ( list [ i ].type );
			body.u32 ( list [ i ].data );

		}

	};

	auto close = [ & ] ( uint32_t name ) {

		body.u16 ( 0x103 );
		body.u16 ( 16 );
		body.u32 ( 24 );
		body.u32 ( 1 );
		body.u32 ( 0xFFFFFFFF );
		body.u32 ( 0xFFFFFFFF );
		body.u32 ( name );

	};

	const attribute_spec manifest [ 3 ] = { { 6, 17, 3, 17 }, { 1, 0xFFFFFFFF, 0x10, 12 }, { 2, 18, 3, 18 } };
	const attribute_spec sdk [ 2 ] = { { 3, 0xFFFFFFFF, 0x10, 21 }, { 4, 0xFFFFFFFF, 0x10, 34 } };
	const attribute_spec internet [ 1 ] = { { 0, 19, 3, 19 } };
	const attribute_spec camera [ 1 ] = { { 0, 20, 3, 20 } };
	const attribute_spec application [ 2 ] = { { 0, 21, 3, 21 }, { 5, 0xFFFFFFFF, 0x12, 0xFFFFFFFF } };
	const attribute_spec activity [ 1 ] = { { 0, 22, 3, 22 } };
	const attribute_spec action [ 1 ] = { { 0, 23, 3, 23 } };
	const attribute_spec category [ 1 ] = { { 0, 24, 3, 24 } };
	const attribute_spec service [ 1 ] = { { 0, 25, 3, 25 } };
	const attribute_spec receiver [ 1 ] = { { 0, 26, 3, 26 } };

	open ( 7, manifest, 3 );
	open ( 8, sdk, 2 );
	close ( 8 );
	open ( 9, internet, 1 );
	close ( 9 );
	open ( 9, camera, 1 );
	close ( 9 );
	open ( 10, application, 2 );
	open ( 11, activity, 1 );
	open ( 12, nullptr, 0 );
	open ( 13, action, 1 );
	close ( 13 );
	open ( 14, category, 1 );
	close ( 14 );
	close ( 12 );
	close ( 11 );
	open ( 15, service, 1 );
	close ( 15 );
	open ( 16, receiver, 1 );
	close ( 16 );
	close ( 10 );
	close ( 7 );

	out.u16 ( 3 );
	out.u16 ( 8 );
	out.u32 ( 8 + pool.bytes.size ( ) + body.bytes.size ( ) );
	out.raw ( pool.bytes.data ( ), pool.bytes.size ( ) );
	out.raw ( body.bytes.data ( ), body.bytes.size ( ) );

}

void loader::android_dex ( crash_bytes& out ) {

	static const char* const strings [ 7 ] = { "<init>", "LDemo;", "V", "I", "run", "add", "II" };
	uint32_t string_ids = 0x70;
	uint32_t type_ids = string_ids + 7 * 4;
	uint32_t proto_ids = type_ids + 3 * 4;
	uint32_t method_ids = proto_ids + 2 * 12;
	uint32_t class_defs = method_ids + 3 * 8;
	uint32_t data = class_defs + 32;
	crash_bytes tail;
	uint32_t string_at [ 7 ];

	for ( int32_t i = 0; i < 7; i++ ) {

		string_at [ i ] = data + tail.at ( );
		android_uleb ( tail, static_cast < uint32_t > ( base::text_length ( strings [ i ] ) ) );
		tail.ascii ( strings [ i ], true );

	}

	tail.align ( 4 );

	uint32_t parameters = data + tail.at ( );

	tail.u32 ( 1 );
	tail.u16 ( 2 );
	tail.align ( 4 );

	uint32_t class_data = data + tail.at ( );

	android_uleb ( tail, 0 );
	android_uleb ( tail, 0 );
	android_uleb ( tail, 2 );
	android_uleb ( tail, 1 );
	android_uleb ( tail, 0 );
	android_uleb ( tail, 0x10001 );
	android_uleb ( tail, 0 );
	android_uleb ( tail, 1 );
	android_uleb ( tail, 9 );
	android_uleb ( tail, 0 );
	android_uleb ( tail, 2 );
	android_uleb ( tail, 1 );
	android_uleb ( tail, 0 );
	tail.align ( 4 );

	uint32_t total = data + tail.at ( );

	out.ascii ( "dex\n035", true );
	out.u32 ( 0 );
	out.zeros ( 20 );
	out.u32 ( total );
	out.u32 ( 0x70 );
	out.u32 ( 0x12345678 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 7 );
	out.u32 ( string_ids );
	out.u32 ( 3 );
	out.u32 ( type_ids );
	out.u32 ( 2 );
	out.u32 ( proto_ids );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 3 );
	out.u32 ( method_ids );
	out.u32 ( 1 );
	out.u32 ( class_defs );
	out.u32 ( total - data );
	out.u32 ( data );

	for ( uint32_t at : string_at )
		out.u32 ( at );

	out.u32 ( 1 );
	out.u32 ( 2 );
	out.u32 ( 3 );
	out.u32 ( 2 );
	out.u32 ( 1 );
	out.u32 ( 0 );
	out.u32 ( 6 );
	out.u32 ( 2 );
	out.u32 ( parameters );
	out.u16 ( 0 );
	out.u16 ( 0 );
	out.u32 ( 0 );
	out.u16 ( 0 );
	out.u16 ( 1 );
	out.u32 ( 5 );
	out.u16 ( 0 );
	out.u16 ( 0 );
	out.u32 ( 4 );
	out.u32 ( 0 );
	out.u32 ( 1 );
	out.u32 ( 0xFFFFFFFF );
	out.u32 ( 0 );
	out.u32 ( 0xFFFFFFFF );
	out.u32 ( 0 );
	out.u32 ( class_data );
	out.u32 ( 0 );
	out.raw ( tail.bytes.data ( ), tail.bytes.size ( ) );

}

void loader::android_oat ( crash_bytes& out, bool counted ) {

	out.ascii ( counted ? "oat\n225" : "oat\n183", true );
	out.u32 ( 0 );
	out.u32 ( 2 );
	out.u32 ( 0 );
	out.u32 ( 1 );
	out.u32 ( 0x40 );
	out.u32 ( 0x1000 );
	out.zeros ( 0x40 - out.at ( ) );
	out.u32 ( 8 );
	out.ascii ( "base.apk", false );
	out.u32 ( 0xABCD );
	out.u32 ( 0 );
	out.u32 ( 0x80 );
	out.zeros ( 0x80 - out.at ( ) );
	out.u32 ( 0x100 );
	out.zeros ( 0x100 - out.at ( ) );
	out.u16 ( 10 );
	out.u16 ( counted ? 0 : 1 );

	if ( counted ) {

		out.u32 ( 3 );
		out.u32 ( 0x1000 );
		out.u32 ( 0x1040 );
		out.u32 ( 0x1080 );

	} else {

		out.u32 ( 4 );
		out.u32 ( 5 );
		out.u32 ( 0x1000 );
		out.u32 ( 0x1080 );

	}

	out.zeros ( 0x1100 - out.at ( ) );

}

void loader::android_vdex ( crash_bytes& out, const crash_bytes& dex ) {

	out.ascii ( "vdex027", true );
	out.u32 ( 2 );
	out.u32 ( 0 );
	out.u32 ( 36 );
	out.u32 ( 4 );
	out.u32 ( 1 );
	out.u32 ( 40 );
	out.u32 ( dex.bytes.size ( ) );
	out.u32 ( 0x1234 );
	out.raw ( dex.bytes.data ( ), dex.bytes.size ( ) );

}

void loader::android_test_manifest ( crash_report& report ) {

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		crash_bytes bytes;
		manifest_info info;

		android_manifest ( bytes, pass == 1 );

		bool ok = read_manifest ( bytes.bytes.data ( ), bytes.bytes.size ( ), info );

		report.check ( ok && base::same_text ( info.package.get ( ), L"com.example.demo" ) && info.version_code == 12 && base::same_text ( info.version_name.get ( ), L"1.2" ) && info.min_sdk == 21 && info.target_sdk == 34, pass ? L"utf-8 manifest header" : L"utf-16 manifest header" );
		report.check ( info.permissions.count ( ) == 2 && base::same_text ( info.permissions [ 1 ].get ( ), L"android.permission.CAMERA" ) && info.debuggable, L"manifest permissions and debuggable" );
		report.check ( base::same_text ( info.application.get ( ), L"com.example.demo.App" ) && base::same_text ( info.main_activity.get ( ), L"com.example.demo.MainActivity" ) && info.activities == 1 && info.services == 1 && info.receivers == 1, L"manifest components and launcher" );

		base::list < base::text > notes;

		manifest_notes ( info, notes );
		report.check ( notes.count ( ) == 4 && base::same_text ( notes [ 0 ].get ( ), L"Android app com.example.demo, version 1.2 (12), SDK 21 to 34, debuggable." ) && base::same_text ( notes [ 3 ].get ( ), L"Permissions: INTERNET, CAMERA." ), L"manifest notes" );

	}

	crash_bytes broken;
	manifest_info info;

	android_manifest ( broken, false );
	broken.bytes [ 0 ] = 9;
	report.check ( !read_manifest ( broken.bytes.data ( ), broken.bytes.size ( ), info ), L"manifest with a bad header" );

	static const char names [ ] = "lib/arm64-v8a/libdemo.solib/armeabi-v7a/libdemo.solib/arm64-v8a/libcore.soclasses.dex";
	static const uint32_t starts [ 4 ] = { 0, 24, 50, 74 };
	static const uint32_t lengths [ 4 ] = { 24, 26, 24, 11 };
	base::list < jvm::zip_entry > entries;
	base::writer line;

	for ( int32_t i = 0; i < 4; i++ ) {

		jvm::zip_entry& item = entries.emplace ( );

		item.name = starts [ i ];
		item.name_length = lengths [ i ];

	}

	apk_libraries ( reinterpret_cast < const uint8_t* > ( names ), entries, line );
	report.check ( base::same_text ( line.text ( ), L"Native libraries for arm64-v8a, armeabi-v7a: libdemo.so, libcore.so." ), L"native library list" );

}

void loader::android_test_oat ( crash_report& report ) {

	crash_bytes dex;
	dex_view view;
	base::list < uint32_t > methods;
	base::writer text;

	android_dex ( dex );

	bool opened = dex_view_open ( dex.bytes.data ( ), dex.bytes.size ( ), view ) && dex_view_class_methods ( view, 0, methods ) && methods.count ( ) == 3 && methods [ 0 ] == 0 && methods [ 1 ] == 1 && methods [ 2 ] == 2;

	report.check ( opened, L"dex class method order" );
	report.check ( dex_view_method ( view, 1, text ) && base::same_text ( text.text ( ), L"LDemo;->add(I)I" ), L"dex method name" );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		crash_bytes oat;
		crash_bytes vdex;
		base::list < oat_named > named;
		oat_header_info head;
		int32_t used = 0;

		android_oat ( oat, pass == 1 );
		android_vdex ( vdex, dex );

		int32_t count = oat_collect ( oat.bytes.data ( ), oat.bytes.size ( ), 0, oat.bytes.size ( ), vdex.bytes.data ( ), vdex.bytes.size ( ), named, head, used );
		bool ok = pass == 1 ? count == 3 && named [ 1 ].address == 0x1040 && base::same_text ( named [ 1 ].name.get ( ), L"LDemo;->add(I)I" ) : count == 2 && named [ 0 ].address == 0x1000 && base::same_text ( named [ 0 ].name.get ( ), L"LDemo;-><init>()V" ) && base::same_text ( named [ 1 ].name.get ( ), L"LDemo;->run()V" );

		report.check ( ok && used == 1 && head.isa == 2, pass ? L"oat 225 counted class" : L"oat 183 bitmap class" );

	}

	crash_bytes oat;
	base::list < uint32_t > code;

	android_oat ( oat, false );
	report.check ( !oat_class_layout ( oat.bytes.data ( ), oat.bytes.size ( ), 0x100, 3, true, 0x1100, code ), L"oat layout mismatch rejected" );

	crash_bytes records;
	oat_header_info head;
	base::list < oat_dex_record > found;

	head.dex_count = 2;
	head.dex_files = 0;
	records.u32 ( 8 );
	records.ascii ( "base.apk", false );
	records.u32 ( 1 );
	records.u32 ( 2 );
	records.u32 ( 3 );
	records.zeros ( 12 );
	records.u32 ( 21 );
	records.ascii ( "base.apk!classes2.dex", false );
	records.u32 ( 4 );
	records.u32 ( 5 );
	records.u32 ( 6 );
	records.zeros ( 16 );
	report.check ( oat_records ( records.bytes.data ( ), records.bytes.size ( ), 0, head, found ) && found.count ( ) == 2 && found [ 1 ].class_offsets == 6 && base::same_text ( found [ 1 ].location.get ( ), L"base.apk!classes2.dex" ), L"oat dex records" );

	base::writer companion;

	oat_companion ( L"C:\\data\\app\\oat\\arm64\\base.odex", companion );
	report.check ( base::same_text ( companion.text ( ), L"C:\\data\\app\\oat\\arm64\\base.vdex" ), L"vdex beside the odex" );

}

void loader::android_test_containers ( crash_report& report ) {

	crash_bytes dex;
	crash_bytes odex;
	base::list < dex_span > spans;
	base::writer kind;

	android_dex ( dex );
	odex.ascii ( "dey\n036", true );
	odex.u32 ( 0x28 );
	odex.u32 ( dex.bytes.size ( ) );
	odex.u32 ( 0x28 + dex.bytes.size ( ) );
	odex.u32 ( 16 );
	odex.u32 ( 0x38 + dex.bytes.size ( ) );
	odex.u32 ( 32 );
	odex.u32 ( 0 );
	odex.u32 ( 0 );
	odex.raw ( dex.bytes.data ( ), dex.bytes.size ( ) );
	odex.zeros ( 48 );

	report.check ( dex_container_spans ( odex.bytes.data ( ), odex.bytes.size ( ), spans, kind ) && spans.count ( ) == 1 && spans [ 0 ].offset == 0x28 && base::contains_folded ( kind.text ( ), L"odex 036" ), L"dalvik odex" );

	crash_bytes vdex;

	android_vdex ( vdex, dex );
	report.check ( dex_container_spans ( vdex.bytes.data ( ), vdex.bytes.size ( ), spans, kind ) && spans.count ( ) == 1 && spans [ 0 ].offset == 40, L"vdex 027 container" );

}

int32_t loader::android_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"android";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	android_test_manifest ( out );
	android_test_oat ( out );
	android_test_containers ( out );
	out.finish ( );

	return out.failures;

}