#include "plugins/models/tools/diff/diff.h"
#include "assets/kv3_text/kv3_text.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t models::diff_docs ( const assets::editable_doc& before, const assets::editable_doc& after, base::list < base::text >& out, int32_t limit ) {

	out.clear ( );

	int32_t changed_blocks = 0;

	for ( int32_t b = 0; b < after.blocks.count ( ) && out.count ( ) < limit; b++ ) {

		const assets::editable_block& now = after.blocks [ static_cast < size_t > ( b ) ];
		wchar_t name [ 8 ] = { };

		assets::fourcc_text ( now.fourcc, name );

		if ( b >= before.blocks.count ( ) ) {

			out.push ( base::text ( base::writer ( ).add ( L"added block " ).add ( name ).text ( ) ) );
			changed_blocks++;

			continue;

		}

		const assets::editable_block& was = before.blocks [ static_cast < size_t > ( b ) ];

		if ( now.structured && was.structured ) {

			base::list < base::text > lines;

			assets::kv3_tree_diff ( was.tree, was.tree.root, now.tree, now.tree.root, name, lines, limit - out.count ( ) );

			if ( !lines.empty ( ) )
				changed_blocks++;

			for ( const base::text& line : lines )
				out.push ( line );

			continue;

		}

		bool same = now.raw.count ( ) == was.raw.count ( );

		for ( int32_t k = 0; same && k < now.raw.count ( ); k++ )
			same = now.raw [ static_cast < size_t > ( k ) ] == was.raw [ static_cast < size_t > ( k ) ];

		if ( !same ) {

			changed_blocks++;
			out.push ( base::text ( base::writer ( ).add ( L"changed raw block " ).add ( name ).add ( L": " ).number ( was.raw.count ( ) ).add ( L" -> " ).number ( now.raw.count ( ) ).add ( L" bytes" ).text ( ) ) );

		}

	}

	return changed_blocks;

}

bool models::editor::model_diff_report ( base::writer& text ) const {

	if ( !model_open )
		return false;

	base::list < base::text > lines;
	int32_t blocks = diff_docs ( model_original, model, lines, diff_line_limit );

	for ( const base::text& line : lines )
		text.add ( line.get ( ) ).add ( L"\n" );

	text.add ( L"changed blocks " ).number ( blocks ).add ( L", differences listed " ).number ( lines.count ( ) );

	return true;

}