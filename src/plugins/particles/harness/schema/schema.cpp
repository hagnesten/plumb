#ifdef PLUMB_HARNESS

#include "plugins/particles/harness/schema/schema.h"
#include "plugins/vpk/harness/assets_test/assets_test.h"
#include "plugins/shared/harness/harness.h"
#include "assets/particle_sim/particle_sim.h"
#include "assets/particle_schema/particle_schema.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void harness::schema_value_of ( const assets::kv3_tree& tree, int32_t item, base::writer& out ) {

	const assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

	auto real = [ & ] ( double value ) {

		if ( value == static_cast < double > ( static_cast < int64_t > ( value ) ) && value < 1e15 && value > -1e15 ) {

			out.number ( static_cast < int64_t > ( value ) );

			return;

		}

		base::writer digits;

		digits.fixed ( value, 6 );

		int32_t end = digits.size ( );

		while ( end > 1 && digits.text ( ) [ end - 1 ] == L'0' )
			end--;

		if ( end > 1 && digits.text ( ) [ end - 1 ] == L'.' )
			end--;

		for ( int32_t i = 0; i < end; i++ )
			out.add ( digits.text ( ) [ i ] );

	};

	switch ( node.kind ) {

		case assets::kv3_kind::BOOLEAN:
			out.add ( node.integer ? L"true" : L"false" );
			break;

		case assets::kv3_kind::INTEGER:
			out.number ( node.integer );
			break;

		case assets::kv3_kind::REAL:
			real ( node.real );
			break;

		case assets::kv3_kind::STRING:
			out.add ( node.text.get ( ) ? node.text.get ( ) : L"" );
			break;

		case assets::kv3_kind::ARRAY:

			for ( int32_t i = 0; i < node.children.count ( ); i++ ) {

				const assets::kv3_item& part = tree.items [ static_cast < size_t > ( node.children [ static_cast < size_t > ( i ) ] ) ];

				if ( i )
					out.add ( L" " );

				if ( part.kind == assets::kv3_kind::INTEGER )
					out.number ( part.integer );
				else if ( part.kind == assets::kv3_kind::REAL )
					real ( part.real );
				else
					out.add ( L"null" );

			}

			break;

		default:
			break;

	}

}

void harness::schema_type_of ( const assets::kv3_tree& tree, int32_t item, base::writer& out ) {

	const assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];
	const wchar_t* key = node.keyed ? node.key.get ( ) : L"";

	switch ( node.kind ) {

		case assets::kv3_kind::BOOLEAN:
			out.add ( L"bool" );
			return;

		case assets::kv3_kind::INTEGER:
			out.add ( L"int" );
			return;

		case assets::kv3_kind::REAL:
			out.add ( L"float" );
			return;

		case assets::kv3_kind::STRING: {

			const wchar_t* text = node.text.get ( ) ? node.text.get ( ) : L"";
			bool upper = *text != 0;
			bool score = false;

			for ( const wchar_t* at = text; *at; at++ ) {

				upper = upper && ( ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) || *at == L'_' );
				score = score || *at == L'_';

			}

			out.add ( upper && score ? L"enum" : base::contains_folded ( text, L"/" ) || base::contains_folded ( text, L".v" ) ? L"resource" : L"string" );

			return;

		}

		case assets::kv3_kind::ARRAY: {

			bool numeric = node.children.count ( ) >= 2 && node.children.count ( ) <= 4;

			for ( int32_t child : node.children )
				numeric = numeric && ( tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::INTEGER || tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::REAL || tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::NONE );

			if ( !numeric ) {

				out.add ( L"array" );

				return;

			}

			if ( node.children.count ( ) >= 3 && ( base::contains_folded ( key, L"color" ) || base::contains_folded ( key, L"tint" ) ) )
				out.add ( L"color" );
			else
				out.add ( L"vector" ).number ( node.children.count ( ) );

			return;

		}

		case assets::kv3_kind::OBJECT: {

			const wchar_t* type = assets::tree_string ( tree, item, L"m_nType" );

			if ( type && base::starts_with ( type, base::text_length ( type ), L"PF_TYPE" ) )
				out.add ( L"float_input" );
			else if ( type && base::starts_with ( type, base::text_length ( type ), L"PVEC_TYPE" ) )
				out.add ( L"vector_input" );
			else
				out.add ( L"object" );

			return;

		}

		default:
			out.add ( L"raw" );
			return;

	}

}

void harness::schema_tally_object ( const assets::kv3_tree& tree, int32_t object, const wchar_t* name, const wchar_t* section, base::list < schema_class_tally >& classes ) {

	int32_t found = -1;

	for ( int32_t k = 0; k < classes.count ( ) && found < 0; k++ )
		found = base::same_text ( classes [ static_cast < size_t > ( k ) ].name.get ( ), name ) ? k : -1;

	if ( found < 0 ) {

		schema_class_tally& made = classes.emplace ( );

		made.name = base::text ( name );
		made.section = base::text ( section );
		found = classes.count ( ) - 1;

	}

	classes [ static_cast < size_t > ( found ) ].uses++;

	for ( int32_t child : tree.items [ static_cast < size_t > ( object ) ].children ) {

		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( child ) ];

		if ( !node.alive || !node.keyed || base::same_text ( node.key.get ( ), L"_class" ) )
			continue;

		base::writer type;
		base::writer value;

		schema_type_of ( tree, child, type );
		schema_value_of ( tree, child, value );

		if ( base::same_text ( type.text ( ), L"float_input" ) )
			schema_tally_object ( tree, child, L"CPerParticleFloatInput", L"input", classes );
		else if ( base::same_text ( type.text ( ), L"vector_input" ) )
			schema_tally_object ( tree, child, L"CPerParticleVecInput", L"input", classes );

		schema_class_tally& owner = classes [ static_cast < size_t > ( found ) ];
		int32_t field = -1;

		for ( int32_t f = 0; f < owner.fields.count ( ) && field < 0; f++ )
			field = base::same_text ( owner.fields [ static_cast < size_t > ( f ) ].key.get ( ), node.key.get ( ) ) ? f : -1;

		if ( field < 0 ) {

			schema_field_tally& made = owner.fields.emplace ( );

			made.key = base::text ( node.key.get ( ) );
			made.type = base::text ( type.text ( ) );
			field = owner.fields.count ( ) - 1;

		}

		schema_field_tally& tally = owner.fields [ static_cast < size_t > ( field ) ];

		tally.count++;

		if ( node.kind == assets::kv3_kind::INTEGER || node.kind == assets::kv3_kind::REAL ) {

			double number = node.kind == assets::kv3_kind::INTEGER ? static_cast < double > ( node.integer ) : node.real;

			tally.low = tally.numeric ? ( number < tally.low ? number : tally.low ) : number;
			tally.high = tally.numeric ? ( number > tally.high ? number : tally.high ) : number;
			tally.numeric = true;

			if ( node.kind == assets::kv3_kind::REAL && base::same_text ( tally.type.get ( ), L"int" ) )
				tally.type = base::text ( L"float" );

		}

		if ( !value.size ( ) && node.kind != assets::kv3_kind::STRING )
			continue;

		int32_t known = -1;

		for ( int32_t v = 0; v < tally.values.count ( ) && known < 0; v++ )
			known = base::same_text ( tally.values [ static_cast < size_t > ( v ) ].get ( ), value.text ( ) ) ? v : -1;

		if ( known >= 0 )
			tally.seen [ static_cast < size_t > ( known ) ]++;
		else if ( tally.values.count ( ) < schema_value_limit ) {

			tally.values.push ( base::text ( value.text ( ) ) );
			tally.seen.push ( 1 );

		}

	}

}

bool harness::schema_mode ( plugin::host& owner ) {

	bind ( owner );


	const wchar_t* archive_path = argument ( L"--particle-schema" );
	const wchar_t* out_path = argument ( L"--particle-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < schema_class_tally > classes;
	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t systems = 0;

	if ( platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"schema", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
			base::list < uint8_t > bytes;
			assets::particle_system system;

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vpcf_c" ) || assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), system ) )
				continue;

			assets::kv3_tree tree;

			if ( !assets::tree_from_document ( system.document, tree ) )
				continue;

			systems++;

			for ( int32_t s = 0; s < assets::schema_section_count; s++ ) {

				int32_t list = assets::tree_child ( tree, tree.root, assets::schema_section_keys [ s ] );

				for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

					int32_t module = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];
					const wchar_t* name = assets::tree_string ( tree, module, L"_class" );

					if ( name && tree.items [ static_cast < size_t > ( module ) ].kind == assets::kv3_kind::OBJECT )
						schema_tally_object ( tree, module, name, assets::schema_section_names [ s ], classes );

				}

			}

			int32_t children = assets::tree_child ( tree, tree.root, L"m_Children" );

			for ( int32_t k = 0; children >= 0 && k < tree.items [ static_cast < size_t > ( children ) ].children.count ( ); k++ )
				schema_tally_object ( tree, tree.items [ static_cast < size_t > ( children ) ].children [ static_cast < size_t > ( k ) ], L"ParticleChildrenInfo_t", L"child", classes );

			schema_tally_object ( tree, tree.root, L"CParticleSystemDefinition", L"system", classes );

		}

		assets::release_archive ( archive );

	}

	append ( report, base::writer ( ).add ( L"S\t" ).number ( systems ) );

	for ( const schema_class_tally& owner : classes ) {

		append ( report, base::writer ( ).add ( L"C\t" ).add ( owner.name.get ( ) ).add ( L"\t" ).add ( owner.section.get ( ) ).add ( L"\t" ).number ( owner.uses ) );

		for ( const schema_field_tally& field : owner.fields ) {

			base::writer line;
			int32_t best = -1;

			for ( int32_t v = 0; v < field.values.count ( ); v++ )
				best = best < 0 || field.seen [ static_cast < size_t > ( v ) ] > field.seen [ static_cast < size_t > ( best ) ] ? v : best;

			line.add ( L"P\t" ).add ( field.key.get ( ) ).add ( L"\t" ).add ( field.type.get ( ) ).add ( L"\t" ).number ( field.count ).add ( L"\t" ).add ( best >= 0 ? field.values [ static_cast < size_t > ( best ) ].get ( ) : L"" ).add ( L"\t" );

			if ( field.numeric )
				line.fixed ( field.low, 3 ).add ( L"\t" ).fixed ( field.high, 3 );
			else
				line.add ( L"\t" );

			line.add ( L"\t" );

			if ( base::same_text ( field.type.get ( ), L"enum" ) )
				for ( int32_t v = 0; v < field.values.count ( ); v++ )
					line.add ( v ? L"," : L"" ).add ( field.values [ static_cast < size_t > ( v ) ].get ( ) );

			append ( report, line );

		}

	}

	write_text ( out_path, report );

	return true;

}

#endif