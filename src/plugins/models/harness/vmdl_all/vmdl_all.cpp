#ifdef PLUMB_HARNESS

#include "plugins/models/harness/vmdl_all/vmdl_all.h"
#include "plugins/models/tools/vmdl_out/vmdl_out.h"
#include "plugins/shared/harness/harness.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_vmdl_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-vmdl-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t written = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t attachments = 0;
	int64_t hitboxes = 0;
	int64_t body_groups = 0;
	int64_t animations = 0;
	int64_t text_bytes = 0;
	int64_t dangling = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"vmdl", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem );

		base::list < assets::outline_item > outline;
		models::vmdl_counts built;
		models::vmdl_counts parsed;
		models::vmdl_counts expected;
		assets::kv3_tree tree;
		assets::kv3_tree back;
		base::list < char > text;
		const wchar_t* failure = nullptr;

		assets::build_model_outline ( doc, mesh, outline );

		for ( const assets::outline_item& item : outline ) {

			expected.attachments += item.kind == assets::outline_kind::ATTACHMENT && item.node >= 0 ? 1 : 0;
			expected.hitboxes += item.kind == assets::outline_kind::HITBOX && item.node >= 0 ? 1 : 0;
			expected.body_groups += item.kind == assets::outline_kind::BODY_GROUP ? 1 : 0;
			expected.animations += item.kind == assets::outline_kind::ANIMATION ? 1 : 0;

		}

		models::build_vmdl ( doc, outline, L"model.glb", tree, built );
		assets::kv3_write_text ( tree, text );
		written++;
		text_bytes += text.count ( );

		if ( !assets::kv3_read_text ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), back, problem ) )
			failure = L"the .vmdl text does not parse back";
		else {

			models::count_vmdl ( back, back.root, parsed );

			if ( parsed.attachments != expected.attachments || parsed.hitboxes != expected.hitboxes || parsed.body_groups != expected.body_groups || parsed.animations != expected.animations || parsed.meshes != 1 )
				failure = L"node counts differ from the model";

		}

		for ( int32_t k = 0; !failure && k < back.items.count ( ); k++ ) {

			const assets::kv3_item& item = back.items [ static_cast < size_t > ( k ) ];

			if ( !item.alive || !item.keyed || item.kind != assets::kv3_kind::STRING || !base::same_text ( item.key.get ( ), L"parent_bone" ) || !item.text.get ( ) || !*item.text.get ( ) || assets::skeleton_bone_count ( doc ) == 0 )
				continue;

			if ( assets::skeleton_bone_index ( doc, item.text.get ( ) ) < 0 ) {

				dangling++;

				if ( listed++ < 40 )
					append ( report, base::writer ( ).add ( L"note: the game model names bone " ).add ( item.text.get ( ) ).add ( L" which its skeleton does not have: " ).add ( entry.path.get ( ) ) );

			}

		}

		attachments += parsed.attachments;
		hitboxes += parsed.hitboxes;
		body_groups += parsed.body_groups;
		animations += parsed.animations;

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" written as .vmdl text " ).number ( written ).add ( L" parsed back with every attachment, hitbox, body group and animation " ).number ( passed ).add ( L" parent bones the game models name but do not have " ).number ( dangling ).add ( L" attachments " ).number ( attachments ).add ( L" hitboxes " ).number ( hitboxes ).add ( L" body groups " ).number ( body_groups ).add ( L" animations " ).number ( animations ).add ( L" text bytes " ).number ( text_bytes ) );
	write_text ( out_path, report );

	return true;

}

#endif