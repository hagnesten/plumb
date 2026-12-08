#ifdef PLUMB_HARNESS

#include "plugins/models/harness/events_all/events_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/nm_motion/nm_motion.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::anim_events_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--anim-events-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	base::list < base::text > classes;
	base::list < int32_t > class_counts;
	int32_t clips = 0;
	int32_t moving = 0;
	int32_t delta_same = 0;
	int32_t linear_same = 0;
	int32_t angular_same = 0;
	int32_t root_edited = 0;
	int32_t with_events = 0;
	int32_t events_edited = 0;
	int64_t events = 0;
	int32_t listed = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"events", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) )
			continue;

		clips++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t data = assets::editable_doc_block ( doc, "DATA" );

		if ( data < 0 || !doc.blocks [ static_cast < size_t > ( data ) ].structured )
			continue;

		assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( data ) ].tree;
		float duration = static_cast < float > ( assets::tree_number ( tree, tree.root, L"m_flDuration", 0.0 ) );
		const wchar_t* failure = nullptr;
		assets::nm_root_motion motion;

		if ( assets::read_root_motion ( tree, tree.root, motion ) && motion.transforms.count ( ) > 1 ) {

			moving++;

			float linear = 0.0f;
			float angular = 0.0f;
			assets::nm_transform delta;
			float gap = 0.0f;

			assets::root_motion_derived ( motion.transforms, duration, linear, angular, delta );

			for ( int32_t k = 0; k < 3; k++ )
				gap = base::max ( gap, math::abs ( delta.translation [ k ] - motion.delta.translation [ k ] ) );

			delta_same += gap <= 1e-3f * ( 1.0f + math::abs ( motion.delta.translation [ 0 ] ) + math::abs ( motion.delta.translation [ 1 ] ) ) ? 1 : 0;
			linear_same += math::abs ( linear - motion.linear ) <= 1e-3f * ( 1.0f + motion.linear ) ? 1 : 0;
			angular_same += math::abs ( angular - motion.angular ) <= 1e-3f * ( 1.0f + motion.angular ) ? 1 : 0;

			base::list < assets::nm_transform > scaled = motion.transforms;

			for ( assets::nm_transform& item : scaled )
				for ( int32_t k = 0; k < 3; k++ )
					item.translation [ k ] *= 2.0f;

			if ( !assets::write_root_motion ( tree, tree.root, scaled ) )
				failure = L"the root motion could not be written";

		}

		base::list < assets::nm_event > list;
		int32_t before_events = 0;

		if ( assets::read_nm_events ( tree, tree.root, list ) && !list.empty ( ) ) {

			with_events++;
			before_events = list.count ( );
			events += list.count ( );

			for ( const assets::nm_event& event : list ) {

				int32_t found = -1;

				for ( int32_t c = 0; c < classes.count ( ) && found < 0; c++ )
					if ( base::same_text ( classes [ static_cast < size_t > ( c ) ].get ( ), event.kind.get ( ) ) )
						found = c;

				if ( found < 0 ) {

					classes.push ( event.kind );
					class_counts.push ( 0 );
					found = classes.count ( ) - 1;

				}

				class_counts [ static_cast < size_t > ( found ) ]++;

			}

			if ( !failure && ( !assets::set_nm_event_time ( tree, tree.root, 0, 0.5f, 0.125f ) || assets::add_nm_event ( tree, tree.root, L"PLUMB_MARK", 0.25f, 0.0625f ) < 0 || ( list.count ( ) > 1 && !assets::remove_nm_event ( tree, tree.root, list.count ( ) - 1 ) ) ) )
				failure = L"the events could not be edited";

		}

		if ( !failure && ( moving > root_edited || before_events ) ) {

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
				failure = L"the clip does not reload identically";
			else {

				const assets::kv3_tree& back = reloaded.blocks [ static_cast < size_t > ( data ) ].tree;
				assets::nm_root_motion again;

				if ( motion.transforms.count ( ) > 1 ) {

					assets::read_root_motion ( back, back.root, again );

					for ( int32_t f = 0; !failure && f < motion.transforms.count ( ); f++ )
						for ( int32_t k = 0; k < 3 && !failure; k++ )
							if ( math::abs ( again.transforms [ static_cast < size_t > ( f ) ].translation [ k ] - motion.transforms [ static_cast < size_t > ( f ) ].translation [ k ] * 2.0f ) > 1e-3f * ( 1.0f + math::abs ( motion.transforms [ static_cast < size_t > ( f ) ].translation [ k ] ) ) )
								failure = L"the doubled root motion did not reload";

					if ( !failure && ( math::abs ( again.linear - motion.linear * 2.0f ) > 1e-3f * ( 1.0f + motion.linear ) || math::abs ( again.angular - motion.angular ) > 1e-5f * ( 1.0f + motion.angular ) ) )
						failure = L"doubling the root motion did not double the linear velocity and keep the angular velocity";

					if ( !failure )
						root_edited++;

				}

				base::list < assets::nm_event > after;

				if ( !failure && before_events ) {

					assets::read_nm_events ( back, back.root, after );

					bool marked = false;

					for ( const assets::nm_event& event : after )
						marked = marked || ( base::same_text ( event.label.get ( ), L"PLUMB_MARK" ) && math::abs ( event.start - 0.25f ) < 1e-6f && math::abs ( event.duration - 0.0625f ) < 1e-6f );

					int32_t wanted = before_events + 1 - ( before_events > 1 ? 1 : 0 );

					if ( after.count ( ) != wanted || !marked || math::abs ( after [ 0 ].start - 0.5f ) > 1e-6f || math::abs ( after [ 0 ].duration - 0.125f ) > 1e-6f ) {

						failure = L"the edited events did not reload";

					}
					else
						events_edited++;

				}

			}

		}

		if ( failure && listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	for ( int32_t c = 0; c < classes.count ( ); c++ )
		append ( report, base::writer ( ).add ( L"class " ).add ( classes [ static_cast < size_t > ( c ) ].get ( ) ).add ( L" " ).number ( class_counts [ static_cast < size_t > ( c ) ] ) );

	append ( report, base::writer ( ).add ( L"clips " ).number ( clips ).add ( L" with moving root motion " ).number ( moving ).add ( L" stored delta matched " ).number ( delta_same ).add ( L" linear velocity matched " ).number ( linear_same ).add ( L" angular velocity matched " ).number ( angular_same ).add ( L" doubled, saved and reloaded " ).number ( root_edited ).add ( L" | with events " ).number ( with_events ).add ( L" events " ).number ( events ).add ( L" moved, added, removed, saved and reloaded " ).number ( events_edited ) );
	write_text ( out_path, report );

	return true;

}

#endif