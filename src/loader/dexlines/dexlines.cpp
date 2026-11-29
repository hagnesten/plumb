#include "loader/dexlines/dexlines.h"

void loader::dex_add_line ( base::list < dex_line >& out, const base::writer& text, uint8_t depth, const wchar_t* note, uint64_t target ) {

	dex_line& made = out.emplace ( );

	made.text.set ( text.text ( ) );
	made.note.set ( note ? note : L"" );
	made.depth = depth;
	made.target = target;

}

void loader::dex_annotation_lines ( const dex_part& part, const dex_annotation& item, uint8_t depth, base::list < dex_line >& out ) {

	base::writer text;
	base::writer note;

	text.add ( L".annotation " ).add ( dex_visibility_name ( item.visibility ) ).add ( L" " );
	dex_type ( part, item.type, text );

	if ( item.visibility == 2 && dex_system_text ( part, item, note ) ) {

		base::writer shown;

		shown.add ( L"; " ).add ( note.text ( ) );
		dex_add_line ( out, text, depth, shown.text ( ), 0 );

	} else
		dex_add_line ( out, text, depth, nullptr, 0 );

	if ( !item.count )
		return;

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = item.body;

	for ( uint32_t k = 0; k < item.count; k++ ) {

		uint32_t name = 0;
		dex_value value;
		base::writer element;

		if ( !dex_element_next ( part, r, name, value ) )
			break;

		dex_string ( part, name, element, false );
		element.add ( L" = " );
		dex_value_text ( part, value, element, 1 );
		dex_add_line ( out, element, static_cast < uint8_t > ( depth + 1 ), nullptr, 0 );

	}

	base::writer end;

	end.add ( L".end annotation" );
	dex_add_line ( out, end, depth, nullptr, 0 );

}

void loader::dex_set_lines ( const dex_part& part, uint32_t set, uint8_t depth, base::list < dex_line >& out ) {

	if ( !set )
		return;

	base::list < dex_annotation > items;

	dex_annotation_set ( part, set, items );

	for ( const dex_annotation& item : items )
		dex_annotation_lines ( part, item, depth, out );

}

void loader::dex_class_lines ( const dex_part& part, uint32_t def, base::list < dex_line >& out ) {

	dex_class_def info;

	if ( !dex_class_read ( part, def, info ) )
		return;

	base::writer text;

	text.add ( L".class " );

	if ( info.access ) {

		dex_access_text ( info.access, 0, text );
		text.add ( L" " );

	}

	dex_type ( part, info.type, text );
	dex_add_line ( out, text, 0, nullptr, 0 );

	if ( info.super != dex_no_index ) {

		text.clear ( );
		text.add ( L".super " );
		dex_type ( part, info.super, text );
		dex_add_line ( out, text, 0, nullptr, 0 );

	}

	base::list < uint32_t > interfaces;

	dex_type_list ( part, info.interfaces, interfaces );

	for ( uint32_t type : interfaces ) {

		text.clear ( );
		text.add ( L".implements " );
		dex_type ( part, type, text );
		dex_add_line ( out, text, 0, nullptr, 0 );

	}

	if ( info.source != dex_no_index ) {

		text.clear ( );
		text.add ( L".source " );
		dex_string ( part, info.source, text, true );
		dex_add_line ( out, text, 0, nullptr, 0 );

	}

	dex_directory directory;
	bool directed = dex_directory_read ( part, def, directory );

	if ( directed )
		dex_set_lines ( part, directory.class_set, 0, out );

	base::list < dex_member_def > members;
	uint32_t ordinal = 0;

	dex_class_members ( part, def, members );

	for ( const dex_member_def& item : members ) {

		if ( item.group > 1 )
			break;

		text.clear ( );
		text.add ( L".field " );

		if ( item.access ) {

			dex_access_text ( item.access, 1, text );
			text.add ( L" " );

		}

		if ( item.index < part.field_count ) {

			uint64_t at = part.field_ids + item.index * 8ull;

			dex_string ( part, dex_u32 ( part, at + 4 ), text, false );
			text.add ( L":" );
			dex_type ( part, dex_u16 ( part, at + 2 ), text );

		} else
			text.add ( L"field@" ).number ( item.index );

		if ( item.group == 0 ) {

			dex_value value;

			if ( dex_static_value ( part, def, ordinal, value ) ) {

				text.add ( L" = " );
				dex_value_text ( part, value, text, 1 );

			}

			ordinal++;

		}

		uint32_t set = 0;

		for ( const dex_member_set& entry : directory.fields ) {

			if ( entry.index == item.index )
				set = entry.offset;

		}

		dex_add_line ( out, text, 0, nullptr, 0 );

		if ( set ) {

			int32_t before = out.count ( );

			dex_set_lines ( part, set, 1, out );

			if ( out.count ( ) > before ) {

				text.clear ( );
				text.add ( L".end field" );
				dex_add_line ( out, text, 0, nullptr, 0 );

			}

		}

	}

}

uint32_t loader::dex_parameter_name ( const dex_debug& info, uint32_t index ) {

	return index < info.parameters.size ( ) ? info.parameters [ index ] : dex_no_index;

}

void loader::dex_method_lines ( const dex_image& image, const dex_method& method, base::list < dex_line >& out ) {

	if ( method.part >= image.parts.size ( ) )
		return;

	const dex_part& part = image.parts [ method.part ];
	dex_debug info;
	dex_directory directory;
	uint32_t method_set = 0;
	uint32_t parameter_list = 0;

	dex_debug_info ( image, method, info );

	if ( dex_directory_read ( part, method.def, directory ) ) {

		for ( const dex_member_set& entry : directory.methods ) {

			if ( entry.index == method.method )
				method_set = entry.offset;

		}

		for ( const dex_member_set& entry : directory.parameters ) {

			if ( entry.index == method.method )
				parameter_list = entry.offset;

		}

	}

	dex_set_lines ( part, method_set, 0, out );

	base::list < uint32_t > sets;
	base::list < uint32_t > types;
	uint32_t first = method.ins <= method.registers ? static_cast < uint32_t > ( method.registers - method.ins ) : 0;
	uint32_t reg = first + ( ( method.access & 0x8 ) ? 0 : 1 );

	dex_annotation_refs ( part, parameter_list, sets );
	dex_method_parameters ( part, method.method, types );

	for ( uint32_t i = 0; i < types.size ( ); i++ ) {

		uint32_t name = dex_parameter_name ( info, i );
		uint32_t set = i < sets.size ( ) ? sets [ i ] : 0;
		base::writer type;

		dex_type ( part, types [ i ], type );

		if ( name != dex_no_index || set ) {

			base::writer text;
			base::writer note;

			text.add ( L".param p" ).number ( reg - first );

			if ( name != dex_no_index ) {

				text.add ( L", " );
				dex_string ( part, name, text, true );

			}

			note.add ( L"; v" ).number ( reg ).add ( L" " ).add ( type.text ( ) );
			dex_add_line ( out, text, 0, note.text ( ), 0 );

			int32_t before = out.count ( );

			dex_set_lines ( part, set, 1, out );

			if ( out.count ( ) > before ) {

				text.clear ( );
				text.add ( L".end param" );
				dex_add_line ( out, text, 0, nullptr, 0 );

			}

		}

		reg += type.text ( ) [ 0 ] == L'J' || type.text ( ) [ 0 ] == L'D' ? 2 : 1;

	}

}

int32_t loader::dex_head_lines ( const dex_image& image, uint64_t item, base::list < dex_line >& out ) {

	out.clear ( );

	int32_t index = dex_method_index ( image, item );

	if ( index < 0 || image.methods [ static_cast < size_t > ( index ) ].item != item )
		return 0;

	const dex_method& method = image.methods [ static_cast < size_t > ( index ) ];
	const dex_head* head = dex_head_at ( image, item );

	if ( head && head->part < image.parts.size ( ) )
		dex_class_lines ( image.parts [ head->part ], head->def, out );

	dex_method_lines ( image, method, out );

	return out.count ( );

}

void loader::dex_method_access ( const dex_image& image, uint64_t item, base::writer& out ) {

	int32_t index = dex_method_index ( image, item );

	if ( index < 0 )
		return;

	dex_access_text ( image.methods [ static_cast < size_t > ( index ) ].access, 2, out );

}
