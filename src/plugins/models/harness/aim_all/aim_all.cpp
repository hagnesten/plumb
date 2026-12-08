#ifdef PLUMB_HARNESS

#include "plugins/models/harness/aim_all/aim_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/ik/ik.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_aim_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-aim-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t chains = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	double worst = 0.0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"aim", archive ) ) {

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
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || mesh.bones.count ( ) < 3 )
			continue;

		int32_t end = -1;
		int32_t depth_best = 0;

		for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

			int32_t depth = 0;

			for ( int32_t at = b; at >= 0 && depth < 64; at = mesh.bones [ static_cast < size_t > ( at ) ].parent ) {

				depth++;

				if ( mesh.bones [ static_cast < size_t > ( at ) ].parent >= at )
					break;

			}

			if ( depth > depth_best ) {

				depth_best = depth;
				end = b;

			}

		}

		if ( depth_best < 4 )
			continue;

		chains++;

		base::list < float > world;

		for ( const assets::model_bone& bone : mesh.bones )
			for ( int32_t k = 0; k < 16; k++ )
				world.push ( bone.world [ k ] );

		base::list < float > before = world;
		const float* e = world.data ( ) + static_cast < size_t > ( end ) * 16;
		const float origin [ 3 ] = { 4.0f, 0.0f, 0.0f };
		const float axis [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float facing [ 3 ] = { e [ 0 ], e [ 1 ], e [ 2 ] };
		float side [ 3 ] = { e [ 4 ], e [ 5 ], e [ 6 ] };
		float target [ 3 ] = { };

		for ( int32_t k = 0; k < 3; k++ )
			target [ k ] = e [ 12 + k ] + facing [ k ] * 60.0f + side [ k ] * 25.0f;

		float error = 1.0f;
		const wchar_t* failure = nullptr;

		if ( !assets::solve_aim ( mesh, world, end, 3, origin, axis, target, &error ) )
			failure = L"the solver refused the chain";
		else if ( !( error < 0.01f ) )
			failure = L"the aim is off by more than half a degree";

		for ( int32_t b = 0; !failure && b < mesh.bones.count ( ); b++ ) {

			int32_t parent = mesh.bones [ static_cast < size_t > ( b ) ].parent;

			if ( parent < 0 || parent >= mesh.bones.count ( ) )
				continue;

			float d0 = 0.0f;
			float d1 = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float a = before [ static_cast < size_t > ( b * 16 + 12 + k ) ] - before [ static_cast < size_t > ( parent * 16 + 12 + k ) ];
				float c = world [ static_cast < size_t > ( b * 16 + 12 + k ) ] - world [ static_cast < size_t > ( parent * 16 + 12 + k ) ];

				d0 += a * a;
				d1 += c * c;

			}

			if ( !( math::abs ( math::sqrt ( d0 ) - math::sqrt ( d1 ) ) <= 1e-3f * ( 1.0f + math::sqrt ( d0 ) ) ) )
				failure = L"a bone length changed";

		}

		worst = worst > error ? worst : error;

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with a bone four deep " ).number ( chains ).add ( L" aimed over three bones at a target off to the side, within half a degree and every bone length kept " ).number ( passed ).add ( L" worst " ).fixed ( worst * 57.29578, 4 ).add ( L" degrees" ) );
	write_text ( out_path, report );

	return true;

}

#endif