#include "plugins/shared/effect_load/effect_load.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool stage::load_effect ( const uint8_t* data, uint64_t size, const wchar_t* path, texture_source& source, assets::particle_scene& out ) {

	out = assets::particle_scene ( );

	assets::particle_entry& root = out.entries.emplace ( );

	root.path.set ( path ? path : L"" );

	if ( !assets::load_particle_system ( data, size, root.system ) ) {

		out.entries.clear ( );

		return false;

	}

	for ( int32_t at = 0; at < out.entries.count ( ) && out.entries.count ( ) < particle_entry_limit; at++ ) {

		base::list < base::text > wanted;

		for ( const assets::particle_child& child : out.entries [ static_cast < size_t > ( at ) ].system.children )
			wanted.push ( child.path );

		for ( const base::text& child_path : wanted ) {

			bool known = false;
			base::writer compiled;

			compiled.add ( child_path.get ( ) ).add ( base::ends_with_folded ( child_path.get ( ), L"_c" ) ? L"" : L"_c" );

			for ( const assets::particle_entry& entry : out.entries )
				known = known || !base::compare_folded ( entry.path.get ( ), compiled.text ( ) ) || !base::compare_folded ( entry.path.get ( ), child_path.get ( ) );

			if ( known || out.entries.count ( ) >= particle_entry_limit )
				continue;

			base::list < uint8_t > bytes;
			assets::particle_entry loaded;

			if ( !source.read_bytes ( compiled.text ( ), bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded.system ) )
				continue;

			loaded.path.set ( child_path.get ( ) );
			out.entries.push ( static_cast < assets::particle_entry&& > ( loaded ) );

		}

	}

	out.entries [ 0 ].path.set ( L"" );

	return true;

}

bool stage::load_effect_path ( const wchar_t* path, texture_source& source, assets::particle_scene& out ) {

	base::list < uint8_t > bytes;

	if ( !path || !*path || !source.read_bytes ( base::writer ( ).add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
		return false;

	return load_effect ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), path, source, out );

}