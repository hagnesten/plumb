#ifdef PLUMB_HARNESS

#include "plugins/materials/harness/roundtrip/roundtrip.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_gate/doc_gate.h"
#include "assets/vmat/vmat.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::same_material ( const uint8_t* before, uint64_t before_size, const uint8_t* after, uint64_t after_size ) {

	assets::material_info left;
	assets::material_info right;
	bool left_ok = assets::read_material ( before, before_size, left );
	bool right_ok = assets::read_material ( after, after_size, right );

	if ( left_ok != right_ok || !base::same_text ( left.shader.get ( ), right.shader.get ( ) ) || left.params.count ( ) != right.params.count ( ) )
		return false;

	for ( int32_t k = 0; k < left.params.count ( ); k++ ) {

		const assets::material_param& a = left.params [ static_cast < size_t > ( k ) ];
		const assets::material_param& b = right.params [ static_cast < size_t > ( k ) ];

		if ( a.kind != b.kind || !base::same_text ( a.name.get ( ), b.name.get ( ) ) || !base::same_text ( a.value.get ( ), b.value.get ( ) ) )
			return false;

	}

	return true;

}

bool harness::material_roundtrip_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--material-roundtrip" );
	const wchar_t* out_path = argument ( L"--material-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	doc_gate::gate_totals totals;

	doc_gate::run_roundtrip ( archive_path, L".vmat_c", same_material, totals, report );
	append ( report, base::writer ( ).add ( L"materials " ).number ( totals.files ).add ( L" loaded " ).number ( totals.loaded ).add ( L" saved and reloaded identically " ).number ( totals.identical ).add ( L" parameters identical " ).number ( totals.extra_same ).add ( L" missing parts " ).number ( totals.skipped ).add ( L" bytes original " ).number ( totals.original_bytes ).add ( L" written " ).number ( totals.written_bytes ) );
	write_text ( out_path, report );

	return true;

}

#endif