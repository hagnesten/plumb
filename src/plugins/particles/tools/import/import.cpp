#include "plugins/particles/tools/import/import.h"
#include "plugins/particles/tools/edits/edits.h"
#include "plugins/particles/tools/document/document.h"
#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/tools/save/save.h"
#include "plugins/particles/tools/autosave/autosave.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void particles::game_path_of ( const wchar_t* entry_path, base::writer& out ) {

	if ( !entry_path )
		return;

	int32_t length = base::text_length ( entry_path );

	if ( length > 2 && entry_path [ length - 2 ] == L'_' && ( entry_path [ length - 1 ] == L'c' || entry_path [ length - 1 ] == L'C' ) )
		length -= 2;

	for ( int32_t i = 0; i < length; i++ )
		out.add ( entry_path [ i ] );

}

uint64_t particles::import_index_key ( const base::list < const wchar_t* >& paths ) {

	uint64_t key = 1469598103934665603ull;

	for ( const wchar_t* path : paths ) {

		for ( const wchar_t* at = path ? path : L""; *at; at++ ) {

			wchar_t code = *at >= L'A' && *at <= L'Z' ? static_cast < wchar_t > ( *at + 32 ) : *at;

			key = ( key ^ static_cast < uint64_t > ( code ) ) * 1099511628211ull;

		}

		key = ( key ^ 0x0Aull ) * 1099511628211ull;

	}

	return key ^ static_cast < uint64_t > ( paths.count ( ) );

}

void particles::import_index_write ( uint64_t key, const base::list < base::text >& words, const base::list < uint8_t >& ready, base::list < uint8_t >& out ) {

	base::writer body;

	body.add ( L"plumb-particle-index 1 " ).hex ( key, 16 ).add ( L' ' ).number ( words.count ( ) ).add ( L'\n' );

	for ( int32_t k = 0; k < words.count ( ); k++ ) {

		body.number ( k < ready.count ( ) ? ready [ static_cast < size_t > ( k ) ] : 0 ).add ( L'\t' );

		for ( const wchar_t* at = words [ static_cast < size_t > ( k ) ].get ( ) ? words [ static_cast < size_t > ( k ) ].get ( ) : L""; *at; at++ )
			body.add ( *at == L'\n' || *at == L'\r' || *at == L'\t' ? L' ' : *at );

		body.add ( L'\n' );

	}

	int32_t length = base::text_length ( body.text ( ) );

	out.clear ( );
	out.resize ( static_cast < size_t > ( length ) * 3 + 4 );
	out.resize ( static_cast < size_t > ( base::max ( base::utf8_from_wide ( body.text ( ), length, reinterpret_cast < char* > ( out.data ( ) ), static_cast < int32_t > ( out.count ( ) ) ), 0 ) ) );

}

bool particles::import_index_read ( const char* text, int64_t length, uint64_t key, base::list < base::text >& words, base::list < uint8_t >& ready ) {

	const char* header = "plumb-particle-index 1 ";
	int64_t at = 0;

	for ( ; header [ at ]; at++ )
		if ( at >= length || text [ at ] != header [ at ] )
			return false;

	uint64_t stored = 0;

	for ( int32_t d = 0; d < 16; d++, at++ ) {

		char digit = at < length ? text [ at ] : 0;
		uint64_t value = digit >= '0' && digit <= '9' ? static_cast < uint64_t > ( digit - '0' ) : digit >= 'A' && digit <= 'F' ? static_cast < uint64_t > ( digit - 'A' + 10 ) : digit >= 'a' && digit <= 'f' ? static_cast < uint64_t > ( digit - 'a' + 10 ) : 16;

		if ( value > 15 )
			return false;

		stored = stored << 4 | value;

	}

	if ( stored != key || at >= length || text [ at ] != ' ' )
		return false;

	int32_t count = 0;

	for ( at++; at < length && text [ at ] >= '0' && text [ at ] <= '9'; at++ )
		count = count * 10 + ( text [ at ] - '0' );

	if ( at >= length || text [ at ] != '\n' || count != words.count ( ) || count != ready.count ( ) )
		return false;

	at++;

	base::list < base::text > read_words;
	base::list < uint8_t > read_ready;
	base::list < wchar_t > wide;

	for ( int32_t k = 0; k < count; k++ ) {

		if ( at + 1 >= length || text [ at ] < '0' || text [ at ] > '2' || text [ at + 1 ] != '\t' )
			return false;

		read_ready.push ( static_cast < uint8_t > ( text [ at ] - '0' ) );
		at += 2;

		int64_t start = at;

		while ( at < length && text [ at ] != '\n' )
			at++;

		if ( at >= length )
			return false;

		int32_t span = static_cast < int32_t > ( at - start );

		wide.resize ( static_cast < size_t > ( span ) + 1 );

		int32_t made = span ? base::wide_from_utf8 ( text + start, span, wide.data ( ), span + 1 ) : 0;

		wide [ static_cast < size_t > ( base::clamp ( made, 0, span ) ) ] = 0;
		read_words.emplace ( ).set ( wide.data ( ) );
		at++;

	}

	words = read_words;
	ready = read_ready;

	return true;

}

void particles::merge_conflicts ( const assets::kv3_tree& ours, const assets::kv3_tree& theirs, base::text& out ) {

	base::writer note;

	auto modules = [ ] ( const assets::kv3_tree& tree, const wchar_t* key ) {

		int32_t list = assets::tree_child ( tree, tree.root, key );
		int32_t count = 0;

		for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ )
			count += tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ] ) ].alive ? 1 : 0;

		return count;

	};

	int32_t our_emitters = modules ( ours, L"m_Emitters" );
	int32_t their_emitters = modules ( theirs, L"m_Emitters" );
	int32_t our_renderers = modules ( ours, L"m_Renderers" );
	int32_t their_renderers = modules ( theirs, L"m_Renderers" );
	double our_max = assets::tree_number ( ours, ours.root, L"m_nMaxParticles", 1000.0 );
	double their_max = assets::tree_number ( theirs, theirs.root, L"m_nMaxParticles", 1000.0 );

	auto join = [ & ] ( ) -> base::writer& { return note.size ( ) ? note.add ( L"; " ) : note; };

	if ( our_emitters > 0 && their_emitters > 0 )
		join ( ).number ( our_emitters + their_emitters ).add ( L" emitters" );

	if ( our_renderers > 0 && their_renderers > 0 )
		join ( ).number ( our_renderers + their_renderers ).add ( L" renderers" );

	if ( our_max != their_max )
		join ( ).add ( L"max particles " ).number ( static_cast < int64_t > ( our_max ) ).add ( L" kept, theirs " ).number ( static_cast < int64_t > ( their_max ) );

	out.set ( note.text ( ) );

}

const wchar_t* particles::path_leaf ( const wchar_t* path ) {

	const wchar_t* leaf = path ? path : L"";

	for ( const wchar_t* at = leaf; *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			leaf = at + 1;

	return leaf;

}

void particles::editor::editor_import_scan ( ) {

	int32_t total = archive_count ( );

	if ( total != editor_import_archive ) {

		editor_import_archive = total;
		editor_import_entries.clear ( );
		editor_import_words.clear ( );
		editor_import_indexed = 0;
		editor_import_revision = 0xFFFFFFFFu;
		editor_thumbs.clear ( );
		editor_import_pick = -1;

		for ( int32_t i = 0; i < total; i++ )
			if ( base::ends_with_folded ( archive_path ( i ), L".vpcf_c" ) )
				editor_import_entries.push ( i );

		editor_import_words.resize ( static_cast < size_t > ( editor_import_entries.count ( ) ) );
		editor_import_ready.fill ( static_cast < size_t > ( editor_import_entries.count ( ) ), 0 );

		base::list < const wchar_t* > paths;

		for ( int32_t entry : editor_import_entries )
			paths.push ( archive_path ( entry ) );

		editor_import_key = import_index_key ( paths );
		editor_import_cached = false;

		base::writer file;
		base::list < char > text;

		if ( !editor_import_entries.empty ( ) && editor_index_file ( file ) && files::read_limited ( file.text ( ), text, import_index_room ) && import_index_read ( text.data ( ), static_cast < int64_t > ( text.count ( ) ), editor_import_key, editor_import_words, editor_import_ready ) ) {

			editor_import_indexed = editor_import_entries.count ( );
			editor_import_cached = true;
			editor_import_revision = 0xFFFFFFFFu;

		}

	}

	bool finishing = editor_import_indexed < editor_import_entries.count ( );

	int32_t done = 0;

	while ( done < import_index_rate && editor_import_indexed < editor_import_entries.count ( ) ) {

		base::list < uint8_t > bytes;
		assets::particle_system loaded;
		base::writer words;
		bool ok = archive_extract ( editor_import_entries [ static_cast < size_t > ( editor_import_indexed ) ], bytes ) && assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded );

		if ( ok )
			for ( const base::text& word : loaded.document.strings )
				words.add ( word.get ( ) ? word.get ( ) : L"" ).add ( L' ' );

		editor_import_words [ static_cast < size_t > ( editor_import_indexed ) ].set ( words.text ( ) );
		editor_import_ready [ static_cast < size_t > ( editor_import_indexed ) ] = ok ? import_loads : import_missing;
		editor_import_indexed++;
		done++;

	}

	if ( done )
		editor_import_revision = 0xFFFFFFFFu;

	base::writer file;

	if ( finishing && editor_import_indexed == editor_import_entries.count ( ) && editor_index_file ( file ) ) {

		base::list < uint8_t > bytes;

		import_index_write ( editor_import_key, editor_import_words, editor_import_ready, bytes );
		write_bytes ( file.text ( ), bytes );

	}

}

void particles::editor::editor_import_info ( int32_t entry, base::writer& out ) const {

	if ( entry < 0 ) {

		out.number ( editor_import_entries.count ( ) ).add ( L" systems" );

		if ( editor_import_indexed < editor_import_entries.count ( ) )
			out.add ( L", indexing contents" );
		else if ( editor_import_cached )
			out.add ( L", contents index loaded from cache" );
		else
			out.add ( L", contents indexed" );

		return;

	}

	if ( entry == editor_merge_entry && !editor_merge_note.empty ( ) ) {

		out.add ( L"Merge conflicts: " ).add ( editor_merge_note.get ( ) );

		return;

	}

	const import_thumb* found = nullptr;

	for ( const import_thumb& thumb : editor_thumbs )
		found = thumb.entry == entry ? &thumb : found;

	if ( !found ) {

		out.add ( L"Loading\x2026" );

		return;

	}

	if ( !found->ok || found->scene.entries.empty ( ) ) {

		out.add ( L"Not on disk in the open archive" );

		return;

	}

	const assets::particle_system& system = found->scene.entries [ 0 ].system;
	int32_t modules = system.pre_emission.count ( ) + system.emitters.count ( ) + system.initializers.count ( ) + system.operators.count ( ) + system.renderers.count ( );
	int32_t live = 0;

	for ( const assets::particle_instance& instance : found->scene.instances )
		live += instance.particles.count ( );

	out.number ( modules ).add ( modules == 1 ? L" module" : L" modules" );
	out.add ( L"  \x00B7  " ).number ( system.children.count ( ) ).add ( system.children.count ( ) == 1 ? L" child" : L" children" );
	out.add ( L"  \x00B7  " ).number ( live ).add ( L" live" );

}

bool particles::editor::editor_index_file ( base::writer& out ) const {

	wchar_t folder [ autosave_path_room ] = { };

	if ( editor_headless ( ) || !platform::settings_folder ( folder, autosave_path_room ) )
		return false;

	base::writer path;

	path.add ( folder ).add ( L"\\particle-index.txt" );
	native_path ( path.text ( ), out );

	return true;

}

void particles::editor::editor_import_filter ( ) {

	if ( editor_import_revision == editor_import_query.revision && editor_import_contents == editor_import_contents_seen )
		return;

	editor_import_revision = editor_import_query.revision;
	editor_import_contents_seen = editor_import_contents;
	editor_import_rows.clear ( );

	const wchar_t* query = editor_import_query.length ? editor_import_query.text : nullptr;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t k = 0; k < editor_import_entries.count ( ); k++ ) {

			if ( ( editor_import_ready [ static_cast < size_t > ( k ) ] == import_missing ) != ( pass == 1 ) )
				continue;

			const wchar_t* path = archive_path ( editor_import_entries [ static_cast < size_t > ( k ) ] );
			bool keep = !query || base::contains_folded ( path, query );

			if ( !keep && editor_import_contents && editor_import_words [ static_cast < size_t > ( k ) ].get ( ) )
				keep = base::contains_folded ( editor_import_words [ static_cast < size_t > ( k ) ].get ( ), query );

			if ( keep )
				editor_import_rows.push ( k );

		}

	}

}

bool particles::editor::editor_game_system ( const wchar_t* game_path, base::list < uint8_t >& bytes, assets::particle_system& out ) const {

	base::writer compiled;

	compiled.add ( game_path ).add ( base::ends_with_folded ( game_path, L"_c" ) ? L"" : L"_c" );

	int32_t entry = archive_find ( compiled.text ( ) );

	return entry >= 0 && archive_extract ( entry, bytes ) && assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out );

}

particles::import_thumb* particles::editor::editor_thumb ( int32_t entry, int32_t& budget ) {

	for ( import_thumb& thumb : editor_thumbs ) {

		if ( thumb.entry == entry ) {

			thumb.used = clock;

			return &thumb;

		}

	}

	if ( budget <= 0 )
		return nullptr;

	budget--;

	if ( editor_thumbs.empty ( ) )
		editor_thumbs.reserve ( thumb_limit );

	import_thumb* slot = nullptr;

	if ( editor_thumbs.count ( ) < thumb_limit )
		slot = &editor_thumbs.emplace ( );
	else {

		slot = &editor_thumbs [ 0 ];

		for ( import_thumb& thumb : editor_thumbs )
			if ( thumb.used < slot->used )
				slot = &thumb;

	}

	*slot = import_thumb ( );
	slot->entry = entry;
	slot->used = clock;

	base::list < uint8_t > bytes;
	assets::particle_system loaded;

	if ( !archive_extract ( entry, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) )
		return slot;

	base::writer root_path;

	game_path_of ( archive_path ( entry ), root_path );

	assets::particle_entry& root = slot->scene.entries.emplace ( );

	root.system = loaded;
	root.path.set ( root_path.text ( ) );

	for ( int32_t at = 0; at < slot->scene.entries.count ( ) && slot->scene.entries.count ( ) < thumb_children; at++ ) {

		base::list < base::text > wanted;

		for ( const assets::particle_child& child : slot->scene.entries [ static_cast < size_t > ( at ) ].system.children )
			wanted.push ( child.path );

		for ( const base::text& path : wanted ) {

			bool known = false;

			for ( const assets::particle_entry& existing : slot->scene.entries )
				known = known || !base::compare_folded ( existing.path.get ( ), path.get ( ) );

			base::list < uint8_t > child_bytes;
			assets::particle_system child_system;

			if ( known || slot->scene.entries.count ( ) >= thumb_children || !editor_game_system ( path.get ( ), child_bytes, child_system ) )
				continue;

			assets::particle_entry& made = slot->scene.entries.emplace ( );

			made.system = child_system;
			made.path = path;

		}

	}

	assets::apply_preview_controls ( slot->scene );
	assets::reset_particle_scene ( slot->scene );
	slot->ok = true;

	return slot;

}

void particles::editor::editor_child_refs ( const assets::kv3_tree& tree, base::list < int32_t >& out ) const {

	out.clear ( );

	int32_t list = assets::tree_child ( tree, tree.root, L"m_Children" );

	if ( list < 0 )
		return;

	for ( int32_t child : tree.items [ static_cast < size_t > ( list ) ].children ) {

		int32_t ref = tree.items [ static_cast < size_t > ( child ) ].alive ? assets::tree_child ( tree, child, L"m_ChildRef" ) : -1;

		if ( ref >= 0 )
			out.push ( ref );

	}

}

void particles::editor::editor_fork_folder ( base::writer& out ) const {

	const wchar_t* root = editor_effect.systems.empty ( ) ? L"" : editor_effect.systems [ 0 ].path.get ( );
	const wchar_t* leaf = path_leaf ( root );

	for ( const wchar_t* at = root; at && at < leaf; at++ )
		out.add ( *at );

	if ( !out.size ( ) )
		out.add ( L"particles/" );

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		out.add ( *at );

	if ( !*leaf )
		out.add ( editor_effect.name.get ( ) );

	out.add ( L'/' );

}

int32_t particles::editor::editor_fork_tree ( const wchar_t* game_path, const wchar_t* folder, int32_t depth ) {

	if ( depth > import_fork_depth || editor_effect.systems.count ( ) >= editor_system_limit )
		return -1;

	base::list < uint8_t > bytes;
	assets::particle_system loaded;

	if ( !editor_game_system ( game_path, bytes, loaded ) )
		return -1;

	base::writer path;
	const wchar_t* leaf = path_leaf ( game_path );
	int32_t number = 1;

	auto make_path = [ & ] ( ) {

		path.clear ( );
		path.add ( folder );

		const wchar_t* dot = nullptr;

		for ( const wchar_t* at = leaf; *at; at++ )
			dot = *at == L'.' ? at : dot;

		for ( const wchar_t* at = leaf; *at && at != dot; at++ )
			path.add ( *at );

		if ( number > 1 )
			path.add ( L'_' ).number ( number );

		path.add ( L".vpcf" );

	};

	make_path ( );

	while ( assets::effect_find_system ( editor_effect, path.text ( ) ) >= 0 && number < 999 ) {

		number++;
		make_path ( );

	}

	int32_t made = assets::effect_add_system ( editor_effect, path.text ( ), false, loaded.document );

	if ( made < 0 )
		return -1;

	editor_effect.systems [ static_cast < size_t > ( made ) ].compiled = bytes;

	base::list < int32_t > refs;

	editor_child_refs ( editor_effect.systems [ static_cast < size_t > ( made ) ].tree, refs );

	for ( int32_t ref : refs ) {

		const wchar_t* text = editor_effect.systems [ static_cast < size_t > ( made ) ].tree.items [ static_cast < size_t > ( ref ) ].text.get ( );
		base::text child_path ( text ? text : L"" );

		if ( child_path.empty ( ) )
			continue;

		int32_t child = editor_fork_tree ( child_path.get ( ), folder, depth + 1 );

		if ( child >= 0 ) {

			base::text forked = editor_effect.systems [ static_cast < size_t > ( child ) ].path;

			assets::tree_set_string ( editor_effect.systems [ static_cast < size_t > ( made ) ].tree, ref, forked.get ( ) );

		}

	}

	return made;

}

bool particles::editor::editor_add_child_ref ( int32_t parent, const wchar_t* path ) {

	if ( parent < 0 || parent >= editor_effect.systems.count ( ) || editor_effect.systems [ static_cast < size_t > ( parent ) ].linked )
		return false;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( parent ) ].tree;
	int32_t list = assets::tree_child ( tree, tree.root, L"m_Children" );

	if ( list < 0 )
		list = assets::tree_add ( tree, tree.root, -1, assets::kv3_kind::ARRAY, L"m_Children" );

	int32_t entry = assets::tree_add ( tree, list, -1, assets::kv3_kind::OBJECT, nullptr );
	int32_t ref = assets::tree_add ( tree, entry, -1, assets::kv3_kind::STRING, L"m_ChildRef" );

	assets::tree_set_string ( tree, ref, path );
	tree.items [ static_cast < size_t > ( ref ) ].flag = editor_resource_flag;
	editor_item = tree.items [ static_cast < size_t > ( entry ) ].id;

	return true;

}

bool particles::editor::editor_import_link ( int32_t entry ) {

	if ( entry < 0 || editor_read_only ( ) )
		return false;

	base::writer path;
	base::writer label;

	game_path_of ( archive_path ( entry ), path );

	if ( !editor_add_child_ref ( editor_system, path.text ( ) ) )
		return false;

	label.add ( L"Link child " ).add ( path_leaf ( path.text ( ) ) );
	editor_changed ( label.text ( ), 0 );

	return true;

}

bool particles::editor::editor_import_fork ( int32_t entry ) {

	if ( entry < 0 || editor_read_only ( ) )
		return false;

	int32_t parent = editor_system;
	base::writer path;
	base::writer folder;
	base::writer label;

	game_path_of ( archive_path ( entry ), path );
	editor_fork_folder ( folder );

	int32_t made = editor_fork_tree ( path.text ( ), folder.text ( ), 0 );

	if ( made < 0 ) {

		editor_note = base::text ( L"That system could not be read from the archive" );

		return false;

	}

	base::text forked = editor_effect.systems [ static_cast < size_t > ( made ) ].path;

	editor_add_child_ref ( parent, forked.get ( ) );
	label.add ( L"Fork child " ).add ( path_leaf ( forked.get ( ) ) );
	editor_changed ( label.text ( ), 0 );

	return true;

}

bool particles::editor::editor_import_merge ( int32_t entry ) {

	if ( entry < 0 || editor_read_only ( ) )
		return false;

	base::list < uint8_t > bytes;
	assets::particle_system loaded;
	assets::kv3_tree source;

	if ( !archive_extract ( entry, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) || !assets::tree_from_document ( loaded.document, source ) )
		return false;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t added = 0;

	merge_conflicts ( tree, source, editor_merge_note );
	editor_merge_entry = entry;

	for ( int32_t s = 0; s < assets::schema_section_count; s++ ) {

		int32_t from = assets::tree_child ( source, source.root, assets::schema_section_keys [ s ] );

		if ( from < 0 )
			continue;

		int32_t to = assets::tree_child ( tree, tree.root, assets::schema_section_keys [ s ] );

		if ( to < 0 )
			to = assets::tree_add ( tree, tree.root, -1, assets::kv3_kind::ARRAY, assets::schema_section_keys [ s ] );

		for ( int32_t module : source.items [ static_cast < size_t > ( from ) ].children ) {

			if ( source.items [ static_cast < size_t > ( module ) ].alive && assets::tree_clone ( source, module, tree, to, -1 ) >= 0 )
				added++;

		}

	}

	if ( !added )
		return false;

	base::writer label;
	base::writer path;

	game_path_of ( archive_path ( entry ), path );
	label.add ( L"Merge " ).number ( added ).add ( added == 1 ? L" module from " : L" modules from " ).add ( path_leaf ( path.text ( ) ) );

	if ( !editor_merge_note.empty ( ) )
		label.add ( L" (conflicts)" );

	editor_changed ( label.text ( ), 0 );

	return true;

}

int32_t particles::editor::editor_fork_all ( ) {

	base::list < base::text > paths;
	int32_t forked = 0;

	for ( const assets::effect_system& system : editor_effect.systems )
		if ( system.linked )
			paths.push ( system.path );

	for ( const base::text& path : paths ) {

		int32_t system = assets::effect_find_system ( editor_effect, path.get ( ) );
		bool referenced = false;

		for ( int32_t s = 0; system >= 0 && s < editor_effect.systems.count ( ) && !referenced; s++ ) {

			const assets::effect_system& other = editor_effect.systems [ static_cast < size_t > ( s ) ];
			base::list < int32_t > refs;

			if ( other.linked )
				continue;

			editor_child_refs ( other.tree, refs );

			for ( int32_t ref : refs )
				referenced = referenced || ( other.tree.items [ static_cast < size_t > ( ref ) ].text.get ( ) && !base::compare_folded ( other.tree.items [ static_cast < size_t > ( ref ) ].text.get ( ), path.get ( ) ) );

		}

		if ( referenced && editor_fork_linked ( system, false ) )
			forked++;

	}

	if ( forked ) {

		editor_changed ( base::writer ( ).add ( L"Fork " ).number ( forked ).add ( forked == 1 ? L" game system" : L" game systems" ).text ( ), 0 );
		editor_system = 0;
		editor_item = 0;

	}

	return forked;

}

bool particles::editor::editor_fork_linked ( int32_t system, bool commit ) {

	if ( system < 0 || system >= editor_effect.systems.count ( ) || !editor_effect.systems [ static_cast < size_t > ( system ) ].linked )
		return false;

	base::text old_path = editor_effect.systems [ static_cast < size_t > ( system ) ].path;
	base::writer folder;

	editor_fork_folder ( folder );

	int32_t made = editor_fork_tree ( old_path.get ( ), folder.text ( ), 0 );

	if ( made < 0 ) {

		editor_note = base::text ( L"That system could not be read from the archive" );

		return false;

	}

	base::text new_path = editor_effect.systems [ static_cast < size_t > ( made ) ].path;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		assets::effect_system& other = editor_effect.systems [ static_cast < size_t > ( s ) ];

		if ( other.linked )
			continue;

		base::list < int32_t > refs;

		editor_child_refs ( other.tree, refs );

		for ( int32_t ref : refs )
			if ( other.tree.items [ static_cast < size_t > ( ref ) ].text.get ( ) && !base::compare_folded ( other.tree.items [ static_cast < size_t > ( ref ) ].text.get ( ), old_path.get ( ) ) )
				assets::tree_set_string ( other.tree, ref, new_path.get ( ) );

	}

	if ( !commit )
		return true;

	base::writer label;

	label.add ( L"Fork " ).add ( path_leaf ( old_path.get ( ) ) ).add ( L" to edit" );
	editor_changed ( label.text ( ), 0 );
	editor_system = assets::effect_find_system ( editor_effect, new_path.get ( ) );
	editor_system = base::max ( editor_system, 0 );
	editor_item = 0;

	return true;

}