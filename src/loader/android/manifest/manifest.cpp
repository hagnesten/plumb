#include "loader/android/manifest/manifest.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

uint32_t loader::axml_u32 ( const axml_reader& r, uint64_t at ) {

	if ( at + 4 > r.size )
		return 0;

	return static_cast < uint32_t > ( r.data [ at ] ) | static_cast < uint32_t > ( r.data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( r.data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( r.data [ at + 3 ] ) << 24;

}

uint32_t loader::axml_u16 ( const axml_reader& r, uint64_t at ) {

	if ( at + 2 > r.size )
		return 0;

	return static_cast < uint32_t > ( r.data [ at ] ) | static_cast < uint32_t > ( r.data [ at + 1 ] ) << 8;

}

bool loader::axml_string ( const axml_reader& r, uint32_t index, base::writer& out ) {

	if ( !r.pool || index >= r.count )
		return false;

	uint64_t at = r.pool + r.starts + axml_u32 ( r, r.pool + r.pool_header + index * 4ull );

	if ( at >= r.size )
		return false;

	if ( r.utf8 ) {

		for ( int32_t skip = 0; skip < 2; skip++ ) {

			uint32_t length = r.data [ at++ ];

			if ( length & 0x80 ) {

				length = ( length & 0x7F ) << 8 | ( at < r.size ? r.data [ at ] : 0 );
				at++;

			}

			if ( skip == 1 ) {

				if ( at + length > r.size || length > 4000 )
					return false;

				wchar_t text [ 4001 ];
				int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( r.data + at ), static_cast < int32_t > ( length ), text, 4000 );

				text [ made > 0 ? made : 0 ] = 0;
				out.add ( text );

			}

		}

		return true;

	}

	uint32_t length = axml_u16 ( r, at );

	at += 2;

	if ( length & 0x8000 ) {

		length = ( length & 0x7FFF ) << 16 | axml_u16 ( r, at );
		at += 2;

	}

	if ( length > 4000 || at + length * 2ull > r.size )
		return false;

	for ( uint32_t i = 0; i < length; i++ )
		out.add ( static_cast < wchar_t > ( axml_u16 ( r, at + i * 2ull ) ) );

	return true;

}

bool loader::axml_attribute ( const axml_reader& r, uint64_t element, const wchar_t* name, uint32_t resource, base::writer& text, int64_t& number ) {

	text.clear ( );
	number = 0;

	uint64_t ext = element + 16;
	uint32_t start = axml_u16 ( r, ext + 8 );
	uint32_t step = axml_u16 ( r, ext + 10 );
	uint32_t count = axml_u16 ( r, ext + 12 );

	if ( step < 20 )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t at = ext + start + static_cast < uint64_t > ( i ) * step;
		uint32_t key = axml_u32 ( r, at + 4 );
		bool match = resource && key < r.id_count && axml_u32 ( r, r.ids + key * 4ull ) == resource;

		if ( !match ) {

			base::writer label;

			match = axml_string ( r, key, label ) && base::same_text ( label.text ( ), name );

		}

		if ( !match )
			continue;

		uint32_t raw = axml_u32 ( r, at + 8 );
		uint32_t type = r.data [ at + 15 < r.size ? at + 15 : 0 ];
		uint32_t value = axml_u32 ( r, at + 16 );

		if ( type == 3 )
			axml_string ( r, value, text );
		else if ( raw != 0xFFFFFFFFu )
			axml_string ( r, raw, text );
		else
			number = type == 0x12 ? ( value ? 1 : 0 ) : static_cast < int64_t > ( static_cast < int32_t > ( value ) );

		return true;

	}

	return false;

}

void loader::manifest_class ( const manifest_info& info, const wchar_t* name, base::writer& out ) {

	out.clear ( );

	if ( name [ 0 ] == L'.' || ( name [ 0 ] && !base::contains_folded ( name, L"." ) ) ) {

		out.add ( info.package.get ( ) );

		if ( name [ 0 ] != L'.' )
			out.add ( L"." );

	}

	out.add ( name );

}

bool loader::read_manifest ( const uint8_t* data, uint64_t size, manifest_info& out ) {

	out = manifest_info ( );

	axml_reader r;

	r.data = data;
	r.size = size;

	if ( size < 8 || axml_u16 ( r, 0 ) != 3 || axml_u16 ( r, 2 ) != 8 || axml_u32 ( r, 4 ) > size )
		return false;

	uint64_t end = axml_u32 ( r, 4 );
	base::writer component;
	bool main_action = false;
	bool launcher = false;

	for ( uint64_t at = 8; at + 8 <= end; ) {

		uint32_t type = axml_u16 ( r, at );
		uint32_t header = axml_u16 ( r, at + 2 );
		uint32_t span = axml_u32 ( r, at + 4 );

		if ( span < 8 || at + span > end )
			break;

		if ( type == 0x0001 ) {

			r.pool = at;
			r.pool_header = header;
			r.count = axml_u32 ( r, at + 8 );
			r.utf8 = ( axml_u32 ( r, at + 16 ) & 0x100 ) != 0;
			r.starts = axml_u32 ( r, at + 20 );

		} else if ( type == 0x0180 ) {

			r.ids = at + header;
			r.id_count = ( span - header ) / 4;

		} else if ( type == 0x0102 || type == 0x0103 ) {

			base::writer tag;
			base::writer text;
			int64_t number = 0;

			axml_string ( r, axml_u32 ( r, at + 20 ), tag );

			const wchar_t* t = tag.text ( );
			bool opening = type == 0x0102;
			bool component_tag = base::same_text ( t, L"activity" ) || base::same_text ( t, L"activity-alias" );

			if ( !opening ) {

				if ( component_tag ) {

					if ( main_action && launcher && out.main_activity.empty ( ) )
						out.main_activity.set ( component.text ( ) );

					component.clear ( );
					main_action = false;
					launcher = false;

				}

			} else if ( base::same_text ( t, L"manifest" ) ) {

				out.found = true;

				if ( axml_attribute ( r, at, L"package", 0, text, number ) )
					out.package.set ( text.text ( ) );

				if ( axml_attribute ( r, at, L"versionCode", 0x0101021B, text, number ) )
					out.version_code = text.text ( ) [ 0 ] ? -1 : number;

				if ( axml_attribute ( r, at, L"versionName", 0x0101021C, text, number ) )
					out.version_name.set ( text.text ( ) );

			} else if ( base::same_text ( t, L"uses-sdk" ) ) {

				if ( axml_attribute ( r, at, L"minSdkVersion", 0x0101020C, text, number ) )
					out.min_sdk = number;

				if ( axml_attribute ( r, at, L"targetSdkVersion", 0x01010270, text, number ) )
					out.target_sdk = number;

			} else if ( base::same_text ( t, L"uses-permission" ) || base::same_text ( t, L"uses-permission-sdk-23" ) ) {

				if ( axml_attribute ( r, at, L"name", 0x01010003, text, number ) && text.text ( ) [ 0 ] )
					out.permissions.push ( base::text ( text.text ( ) ) );

			} else if ( base::same_text ( t, L"application" ) ) {

				if ( axml_attribute ( r, at, L"name", 0x01010003, text, number ) && text.text ( ) [ 0 ] ) {

					base::writer full;

					manifest_class ( out, text.text ( ), full );
					out.application.set ( full.text ( ) );

				}

				if ( axml_attribute ( r, at, L"debuggable", 0x0101000F, text, number ) )
					out.debuggable = number != 0;

			} else if ( component_tag ) {

				out.activities++;
				component.clear ( );

				if ( axml_attribute ( r, at, base::same_text ( t, L"activity-alias" ) ? L"targetActivity" : L"name", base::same_text ( t, L"activity-alias" ) ? 0x01010202 : 0x01010003, text, number ) )
					manifest_class ( out, text.text ( ), component );

			} else if ( base::same_text ( t, L"service" ) )
				out.services++;
			else if ( base::same_text ( t, L"receiver" ) )
				out.receivers++;
			else if ( base::same_text ( t, L"provider" ) )
				out.providers++;
			else if ( base::same_text ( t, L"action" ) ) {

				if ( axml_attribute ( r, at, L"name", 0x01010003, text, number ) && base::same_text ( text.text ( ), L"android.intent.action.MAIN" ) )
					main_action = true;

			} else if ( base::same_text ( t, L"category" ) ) {

				if ( axml_attribute ( r, at, L"name", 0x01010003, text, number ) && base::same_text ( text.text ( ), L"android.intent.category.LAUNCHER" ) )
					launcher = true;

			}

		}

		at += span;

	}

	return out.found;

}

void loader::manifest_notes ( const manifest_info& info, base::list < base::text >& out ) {

	base::writer line;

	line.add ( L"Android app " ).add ( info.package.empty ( ) ? L"(no package name)" : info.package.get ( ) );

	if ( !info.version_name.empty ( ) || info.version_code >= 0 ) {

		line.add ( L", version " ).add ( info.version_name.empty ( ) ? L"" : info.version_name.get ( ) );

		if ( info.version_code >= 0 )
			line.add ( info.version_name.empty ( ) ? L"" : L" " ).add ( L"(" ).number ( info.version_code ).add ( L")" );

	}

	if ( info.min_sdk || info.target_sdk ) {

		line.add ( L", SDK " );

		if ( info.min_sdk )
			line.number ( info.min_sdk );

		if ( info.target_sdk && info.target_sdk != info.min_sdk )
			line.add ( info.min_sdk ? L" to " : L"target " ).number ( info.target_sdk );

	}

	line.add ( info.debuggable ? L", debuggable." : L"." );
	out.push ( base::text ( line.text ( ) ) );

	if ( !info.application.empty ( ) || !info.main_activity.empty ( ) ) {

		line.clear ( );

		if ( !info.application.empty ( ) )
			line.add ( L"Application class " ).add ( info.application.get ( ) );

		if ( !info.main_activity.empty ( ) )
			line.add ( info.application.empty ( ) ? L"Main activity " : L", main activity " ).add ( info.main_activity.get ( ) );

		line.add ( L"." );
		out.push ( base::text ( line.text ( ) ) );

	}

	line.clear ( );
	line.add ( L"Components: " ).number ( info.activities ).add ( info.activities == 1 ? L" activity, " : L" activities, " ).number ( info.services ).add ( info.services == 1 ? L" service, " : L" services, " ).number ( info.receivers ).add ( info.receivers == 1 ? L" receiver, " : L" receivers, " ).number ( info.providers ).add ( info.providers == 1 ? L" provider." : L" providers." );
	out.push ( base::text ( line.text ( ) ) );

	if ( info.permissions.empty ( ) )
		return;

	line.clear ( );
	line.add ( L"Permissions:" );

	for ( int32_t i = 0; i < info.permissions.count ( ); i++ ) {

		const wchar_t* name = info.permissions [ static_cast < size_t > ( i ) ].get ( );
		int32_t length = base::text_length ( name );

		if ( base::starts_with ( name, length, L"android.permission." ) )
			name += 19;

		line.add ( i ? L", " : L" " ).add ( name );

	}

	line.add ( L"." );
	out.push ( base::text ( line.text ( ) ) );

}

void loader::apk_libraries ( const uint8_t* data, const base::list < jvm::zip_entry >& entries, base::writer& out ) {

	out.clear ( );

	base::list < base::text > names;
	base::list < base::text > abis;

	for ( const jvm::zip_entry& item : entries ) {

		if ( item.name_length < 8 || item.name_length > 300 || !jvm::zip_name_ends ( data, item, ".so" ) )
			continue;

		const uint8_t* text = data + item.name;

		if ( text [ 0 ] != 'l' || text [ 1 ] != 'i' || text [ 2 ] != 'b' || text [ 3 ] != '/' )
			continue;

		wchar_t abi [ 64 ];
		wchar_t file [ 256 ];
		uint32_t k = 4;
		int32_t a = 0;
		int32_t f = 0;

		while ( k < item.name_length && text [ k ] != '/' && a < 63 )
			abi [ a++ ] = static_cast < wchar_t > ( text [ k++ ] );

		abi [ a ] = 0;
		k++;

		while ( k < item.name_length && f < 255 )
			file [ f++ ] = static_cast < wchar_t > ( text [ k++ ] );

		file [ f ] = 0;

		if ( !a || !f || base::contains_folded ( file, L"/" ) )
			continue;

		bool known = false;

		for ( const base::text& name : names )
			known = known || base::same_text ( name.get ( ), file );

		if ( !known )
			names.push ( base::text ( file ) );

		known = false;

		for ( const base::text& name : abis )
			known = known || base::same_text ( name.get ( ), abi );

		if ( !known )
			abis.push ( base::text ( abi ) );

	}

	if ( names.empty ( ) )
		return;

	out.add ( L"Native libraries" );

	for ( int32_t i = 0; i < abis.count ( ); i++ )
		out.add ( i ? L", " : L" for " ).add ( abis [ static_cast < size_t > ( i ) ].get ( ) );

	out.add ( L":" );

	for ( int32_t i = 0; i < names.count ( ) && i < 12; i++ )
		out.add ( i ? L", " : L" " ).add ( names [ static_cast < size_t > ( i ) ].get ( ) );

	out.add ( names.count ( ) > 12 ? L", ..." : L"." );

}

void loader::apk_details ( binary& file, const base::list < jvm::zip_entry >& entries ) {

	for ( const jvm::zip_entry& item : entries ) {

		if ( item.name_length != 19 || !jvm::zip_name_ends ( file.data, item, "AndroidManifest.xml" ) )
			continue;

		base::list < uint8_t > bytes;
		manifest_info info;

		if ( jvm::zip_extract ( file.data, file.size, item, bytes ) && read_manifest ( bytes.data ( ), bytes.size ( ), info ) )
			manifest_notes ( info, file.notes );

		break;

	}

	base::writer libraries;

	apk_libraries ( file.data, entries, libraries );

	if ( libraries.text ( ) [ 0 ] )
		file.notes.push ( base::text ( libraries.text ( ) ) );

}