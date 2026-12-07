#include "assets/editable_doc/editable_doc.h"
#include "assets/resource_writer/resource_writer.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/kv3/kv3.h"
#include "assets/panorama/panorama.h"

void assets::fourcc_text ( uint32_t fourcc, wchar_t* out ) {

	for ( int32_t i = 0; i < 4; i++ ) {

		uint32_t letter = ( fourcc >> ( i * 8 ) ) & 0xFFu;

		out [ i ] = letter >= 32 && letter < 127 ? static_cast < wchar_t > ( letter ) : L'?';

	}

	out [ 4 ] = 0;

}

bool assets::load_editable_doc ( const uint8_t* data, uint64_t size, editable_doc& out ) {

	out.blocks.clear ( );

	base::list < resource_block_out > blocks;

	if ( !read_resource_blocks ( data, size, blocks, out.version ) || blocks.empty ( ) )
		return false;

	for ( const resource_block_out& block : blocks ) {

		editable_block& made = out.blocks.emplace ( );
		kv3_document document;

		made.fourcc = block.fourcc;

		if ( block.data.count ( ) >= 4 && parse_kv3 ( block.data.data ( ), static_cast < uint64_t > ( block.data.count ( ) ), document ) && !document.nodes.empty ( ) && tree_from_document ( document, made.tree ) )
			made.structured = true;
		else
			made.raw = block.data;

	}

	return true;

}

bool assets::save_editable_doc ( const editable_doc& doc, base::list < uint8_t >& out ) {

	base::list < resource_block_out > blocks;

	for ( const editable_block& block : doc.blocks ) {

		resource_block_out& made = blocks.emplace ( );

		made.fourcc = block.fourcc;

		if ( !block.structured )
			made.data = block.raw;
		else if ( !kv3_write_binary ( block.tree, true, made.data ) )
			return false;

	}

	write_resource ( blocks, doc.version, out );

	return true;

}

int32_t assets::editable_doc_block ( const editable_doc& doc, const char* name ) {

	uint32_t fourcc = 0;

	for ( int32_t i = 0; i < 4 && name [ i ]; i++ )
		fourcc |= static_cast < uint32_t > ( static_cast < uint8_t > ( name [ i ] ) ) << ( i * 8 );

	for ( int32_t i = 0; i < doc.blocks.count ( ); i++ )
		if ( doc.blocks [ static_cast < size_t > ( i ) ].fourcc == fourcc )
			return i;

	return -1;

}

bool assets::compare_editable_docs ( const editable_doc& a, const editable_doc& b, editable_compare& out ) {

	out = editable_compare ( );
	out.blocks = a.blocks.count ( );

	if ( a.blocks.count ( ) != b.blocks.count ( ) || a.version != b.version ) {

		out.differing = 1;

		return false;

	}

	for ( int32_t i = 0; i < a.blocks.count ( ); i++ ) {

		const editable_block& left = a.blocks [ static_cast < size_t > ( i ) ];
		const editable_block& right = b.blocks [ static_cast < size_t > ( i ) ];
		bool same = left.fourcc == right.fourcc && left.structured == right.structured;

		if ( same && left.structured ) {

			kv3_document left_document;
			kv3_document right_document;
			base::list < wchar_t > left_text;
			base::list < wchar_t > right_text;

			tree_to_document ( left.tree, left_document );
			tree_to_document ( right.tree, right_document );
			kv3_text ( left_document, 0, 0, left_text );
			kv3_text ( right_document, 0, 0, right_text );
			same = left_text.count ( ) == right_text.count ( );

			for ( int32_t k = 0; same && k < left_text.count ( ); k++ )
				same = left_text [ static_cast < size_t > ( k ) ] == right_text [ static_cast < size_t > ( k ) ];

			out.structured++;

		} else if ( same ) {

			same = left.raw.count ( ) == right.raw.count ( );

			for ( int32_t k = 0; same && k < left.raw.count ( ); k++ )
				same = left.raw [ static_cast < size_t > ( k ) ] == right.raw [ static_cast < size_t > ( k ) ];

			out.raw++;

		}

		if ( !same ) {

			if ( !out.differing )
				out.first_fourcc = left.fourcc;

			out.differing++;

		}

	}

	return out.differing == 0;

}