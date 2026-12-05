#include "loader/il2cpp/binding/binding.h"
#include "loader/il2cpp/typing/typing.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"
#include "platform/files/files.h"

bool loader::il2cpp_metadata_path ( const wchar_t* binary_path, base::writer& out ) {

	out.clear ( );

	int32_t length = base::text_length ( binary_path );
	int32_t slash = -1;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( binary_path [ i ] == L'\\' || binary_path [ i ] == L'/' )
			slash = i;

	}

	if ( slash < 0 )
		return false;

	base::writer folder;

	for ( int32_t i = 0; i < slash; i++ )
		folder.add ( binary_path [ i ] );

	base::list < platform::folder_entry > entries;

	if ( !platform::list_folder ( folder.text ( ), entries ) )
		return false;

	for ( const platform::folder_entry& item : entries ) {

		if ( !item.folder || !base::ends_with_folded ( item.name.get ( ), L"_Data" ) )
			continue;

		base::writer candidate;

		candidate.add ( folder.text ( ) ).add ( L"\\" ).add ( item.name.get ( ) ).add ( L"\\il2cpp_data\\Metadata\\global-metadata.dat" );

		if ( platform::exists ( candidate.text ( ) ) ) {

			out.add ( candidate.text ( ) );

			return true;

		}

	}

	return false;

}

bool loader::il2cpp_read_pointer ( const binary& file, uint64_t address, uint32_t width, uint64_t& out ) {

	uint64_t offset = 0;

	out = 0;

	if ( !file.offset_of ( address, offset ) || offset + width > file.size )
		return false;

	for ( uint32_t i = 0; i < width; i++ )
		out |= static_cast < uint64_t > ( file.data [ offset + i ] ) << ( i * 8 );

	return true;

}

bool loader::il2cpp_in_code ( const binary& file, uint64_t address ) {

	int32_t place = file.section_at ( address );

	return place >= 0 && file.sections [ static_cast < size_t > ( place ) ].execute;

}

int32_t loader::il2cpp_find_modules ( const binary& file, const il2cpp_metadata& m, base::list < il2cpp_module >& out ) {

	out.clear ( );

	uint32_t width = file.wide ( ) ? 8 : 4;
	int32_t images = il2cpp_image_count ( m );
	base::list < il2cpp_string_hit > hits;

	for ( const section& item : file.sections ) {

		if ( item.execute || !item.raw || item.offset >= file.size || item.type == kind::HEADER )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( uint64_t at = item.offset; at + 5 < end; at++ ) {

			if ( ( at > item.offset && file.data [ at - 1 ] ) || file.data [ at ] < 0x20 )
				continue;

			uint64_t stop = at;

			while ( stop < end && file.data [ stop ] >= 0x20 && file.data [ stop ] < 0x7F && stop - at < 256 )
				stop++;

			if ( stop >= end || file.data [ stop ] || stop - at < 5 || file.data [ stop - 4 ] != '.' || ( file.data [ stop - 3 ] | 0x20 ) != 'd' || ( file.data [ stop - 2 ] | 0x20 ) != 'l' || ( file.data [ stop - 1 ] | 0x20 ) != 'l' ) {

				at = stop;

				continue;

			}

			for ( int32_t i = 0; i < images; i++ ) {

				il2cpp_image_view image;
				const char* name = il2cpp_image ( m, i, image ) ? il2cpp_string ( m, image.name ) : nullptr;
				bool same = name != nullptr;

				for ( uint64_t k = 0; same && k <= stop - at; k++ )
					same = static_cast < uint8_t > ( name [ k ] ) == ( k == stop - at ? 0 : file.data [ at + k ] );

				uint64_t address = 0;

				if ( same && file.address_of ( at, address ) ) {

					il2cpp_string_hit& made = hits.emplace ( );

					made.address = address;
					made.image = i;

				}

			}

			at = stop;

		}

	}

	if ( hits.empty ( ) )
		return 0;

	base::sort ( hits.data ( ), hits.count ( ), [ ] ( const il2cpp_string_hit& a, const il2cpp_string_hit& b ) { return a.address < b.address; } );

	base::list < bool > found;

	for ( int32_t i = 0; i < images; i++ )
		found.push ( false );

	for ( const section& item : file.sections ) {

		if ( item.execute || !item.raw || item.offset >= file.size || item.type == kind::HEADER )
			continue;

		uint64_t end = base::min ( item.offset + item.raw, file.size );
		uint64_t first = ( item.offset + width - 1 ) & ~static_cast < uint64_t > ( width - 1 );

		for ( uint64_t at = first; at + width * 3 <= end; at += width ) {

			uint64_t value = 0;

			for ( uint32_t i = 0; i < width; i++ )
				value |= static_cast < uint64_t > ( file.data [ at + i ] ) << ( i * 8 );

			if ( value < hits [ 0 ].address || value > hits.back ( ).address )
				continue;

			int32_t low = 0;
			int32_t high = hits.count ( ) - 1;
			int32_t hit = -1;

			while ( low <= high ) {

				int32_t middle = ( low + high ) / 2;

				if ( hits [ static_cast < size_t > ( middle ) ].address == value ) {

					hit = middle;

					break;

				}

				if ( hits [ static_cast < size_t > ( middle ) ].address < value )
					low = middle + 1;
				else
					high = middle - 1;

			}

			if ( hit < 0 || found [ static_cast < size_t > ( hits [ static_cast < size_t > ( hit ) ].image ) ] )
				continue;

			uint32_t count = static_cast < uint32_t > ( file.data [ at + width ] | file.data [ at + width + 1 ] << 8 | file.data [ at + width + 2 ] << 16 | static_cast < uint32_t > ( file.data [ at + width + 3 ] ) << 24 );
			uint64_t pointers = 0;
			uint64_t module = 0;

			for ( uint32_t i = 0; i < width; i++ )
				pointers |= static_cast < uint64_t > ( file.data [ at + width * 2 + i ] ) << ( i * 8 );

			if ( !count || count > 2000000 || !file.address_of ( at, module ) )
				continue;

			uint64_t sample = 0;
			bool plausible = false;

			for ( uint32_t k = 0; k < count && k < 64 && !plausible; k++ ) {

				if ( !il2cpp_read_pointer ( file, pointers + k * width, width, sample ) )
					break;

				plausible = sample && il2cpp_in_code ( file, sample );

			}

			if ( !plausible )
				continue;

			il2cpp_image_view image;
			il2cpp_module& made = out.emplace ( );

			il2cpp_image ( m, hits [ static_cast < size_t > ( hit ) ].image, image );

			const char* name = il2cpp_string ( m, image.name );
			wchar_t text [ 260 ];
			int32_t n = 0;

			for ( ; name && name [ n ] && n < 259; n++ )
				text [ n ] = static_cast < wchar_t > ( name [ n ] );

			text [ n ] = 0;
			made.name.set ( text );
			made.address = module;
			made.pointers = pointers;
			made.count = count;
			found [ static_cast < size_t > ( hits [ static_cast < size_t > ( hit ) ].image ) ] = true;

		}

	}

	return out.count ( );

}

int32_t loader::il2cpp_collect ( const il2cpp_typing& t, const base::list < il2cpp_module >& modules, base::list < il2cpp_named >& out ) {

	out.clear ( );

	const binary& file = *t.file;
	const il2cpp_metadata& m = *t.m;
	uint32_t width = file.wide ( ) ? 8 : 4;

	for ( int32_t i = 0; i < il2cpp_image_count ( m ); i++ ) {

		il2cpp_image_view image;

		if ( !il2cpp_image ( m, i, image ) )
			continue;

		const char* image_name = il2cpp_string ( m, image.name );
		const il2cpp_module* module = nullptr;

		for ( const il2cpp_module& item : modules ) {

			bool same = image_name != nullptr;
			const wchar_t* text = item.name.get ( );

			for ( int32_t k = 0; same; k++ ) {

				same = static_cast < wchar_t > ( static_cast < uint8_t > ( image_name [ k ] ) ) == text [ k ];

				if ( !text [ k ] )
					break;

			}

			if ( same )
				module = &item;

		}

		if ( !module )
			continue;

		for ( int32_t index = image.type_start; index < image.type_start + image.type_count; index++ ) {

			il2cpp_type_view type;

			if ( !il2cpp_type ( m, index, type ) || type.method_start < 0 )
				continue;

			for ( int32_t k = 0; k < type.method_count; k++ ) {

				il2cpp_method_view method;

				if ( !il2cpp_method ( m, type.method_start + k, method ) )
					continue;

				uint32_t rid = method.token & 0x00FFFFFF;
				uint64_t pointer = 0;

				if ( !rid || rid > module->count || !il2cpp_read_pointer ( file, module->pointers + ( rid - 1 ) * static_cast < uint64_t > ( width ), width, pointer ) || !pointer || !il2cpp_in_code ( file, pointer ) )
					continue;

				base::writer text;

				il2cpp_method_name ( t, index, type.method_start + k, text );

				il2cpp_named& made = out.emplace ( );

				made.address = pointer;
				made.name.set ( text.text ( ) );
				made.definition = index;
				made.method = type.method_start + k;

			}

		}

	}

	base::sort ( out.data ( ), out.count ( ), [ ] ( const il2cpp_named& a, const il2cpp_named& b ) { return a.address < b.address; } );

	return out.count ( );

}

int32_t loader::il2cpp_bind ( binary& file, const il2cpp_metadata& m, const wchar_t* label ) {

	base::list < il2cpp_module > modules;
	base::list < il2cpp_named > named;
	il2cpp_typing t;

	t.file = &file;
	t.m = &m;
	t.width = file.wide ( ) ? 8 : 4;

	bool registered = il2cpp_find_registration ( file, m, t.registration );

	il2cpp_find_modules ( file, m, modules );
	il2cpp_collect ( t, modules, named );

	base::sort ( file.functions.data ( ), file.functions.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	base::list < symbol > added;
	uint64_t last = ~0ull;

	for ( il2cpp_named& item : named ) {

		if ( item.address == last )
			continue;

		last = item.address;

		int32_t low = 0;
		int32_t high = file.functions.count ( ) - 1;
		bool taken = false;

		while ( low <= high && !taken ) {

			int32_t middle = ( low + high ) / 2;
			uint64_t value = file.functions [ static_cast < size_t > ( middle ) ].address;

			taken = value == item.address;

			if ( value < item.address )
				low = middle + 1;
			else
				high = middle - 1;

		}

		if ( taken )
			continue;

		symbol& made = added.emplace ( );

		made.name = base::move ( item.name );
		made.address = item.address;
		made.type = symbol_kind::DEBUG;

		base::writer shape;

		if ( file.wide ( ) && il2cpp_prototype ( t, item.definition, item.method, shape ) ) {

			declared_prototype& typed = file.prototypes.emplace ( );

			typed.address = item.address;
			typed.text.set ( shape.text ( ) );

		}

	}

	for ( symbol& item : added )
		file.functions.push ( base::move ( item ) );

	base::sort ( file.functions.data ( ), file.functions.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	if ( registered && file.wide ( ) )
		il2cpp_records ( t, file.records );

	base::writer line;

	line.add ( L"IL2CPP metadata v" ).number ( m.version ).add ( L" from " ).add ( label ).add ( L": " ).grouped ( static_cast < uint64_t > ( il2cpp_image_count ( m ) ) ).add ( L" images, " ).grouped ( static_cast < uint64_t > ( il2cpp_type_count ( m ) ) ).add ( L" types, " ).grouped ( static_cast < uint64_t > ( il2cpp_method_count ( m ) ) ).add ( L" methods, " ).grouped ( static_cast < uint64_t > ( il2cpp_field_count ( m ) ) ).add ( L" fields. Named " ).grouped ( static_cast < uint64_t > ( added.count ( ) ) ).add ( L" methods from " ).number ( modules.count ( ) ).add ( modules.count ( ) == 1 ? L" code module." : L" code modules." );

	if ( registered && file.wide ( ) )
		line.add ( L" Typed " ).grouped ( static_cast < uint64_t > ( file.prototypes.count ( ) ) ).add ( L" prototypes and " ).grouped ( static_cast < uint64_t > ( file.records.count ( ) ) ).add ( L" class structures from the metadata registration." );
	else if ( file.wide ( ) )
		line.add ( L" The metadata registration wasn't found, so " ).grouped ( static_cast < uint64_t > ( file.prototypes.count ( ) ) ).add ( L" prototypes carry names, this and MethodInfo without types." );

	file.notes.push ( base::text ( line.text ( ) ) );

	return added.count ( );

}

bool loader::il2cpp_apply ( binary& file ) {

	if ( file.type != format::PE64 && file.type != format::PE32 )
		return false;

	bool runtime = base::same_text ( file.name.get ( ), L"GameAssembly.dll" ) || base::compare_folded ( file.name.get ( ), L"GameAssembly.dll" ) == 0;

	for ( const exported& item : file.exports )
		runtime = runtime || base::same_text ( item.name.get ( ), L"il2cpp_init" );

	if ( !runtime )
		return false;

	base::writer path;
	platform::mapping metadata;

	if ( !il2cpp_metadata_path ( file.path.get ( ), path ) || !platform::map_file ( path.text ( ), true, metadata ) ) {

		file.notes.push ( base::text ( L"This is a Unity IL2CPP runtime, but no il2cpp_data\\Metadata\\global-metadata.dat was found beside it." ) );

		return false;

	}

	il2cpp_metadata m;

	if ( !il2cpp_open ( metadata.data, metadata.size, m ) ) {

		uint32_t version = metadata.size >= 8 ? static_cast < uint32_t > ( metadata.data [ 4 ] | metadata.data [ 5 ] << 8 ) : 0;

		file.notes.push ( base::text ( base::writer ( ).add ( L"IL2CPP metadata version " ).number ( version ).add ( L" isn't supported yet, so methods keep their addresses as names." ).text ( ) ) );
		platform::unmap_file ( metadata );

		return false;

	}

	const wchar_t* label = path.text ( );

	for ( const wchar_t* at = path.text ( ); *at; at++ ) {

		if ( *at == L'\\' || *at == L'/' )
			label = at + 1;

	}

	il2cpp_bind ( file, m, label );
	platform::unmap_file ( metadata );

	return true;

}