#include "assets/vmat/vmat.h"
#include "assets/source2/source2.h"

const wchar_t* const assets::material_section_names [ 5 ] = { L"Integers", L"Floats", L"Vectors", L"Textures", L"Attributes" };

void assets::material_vector_text ( const kv3_document& document, int32_t node, base::writer& out ) {

	for ( int32_t k = 0; k < kv3_count ( document, node ); k++ ) {

		if ( k )
			out.add ( L"  " );

		out.fixed ( kv3_real ( document, kv3_element ( document, node, k ), nullptr, 0.0 ), 3 );

	}

}

bool assets::read_material ( const uint8_t* data, uint64_t size, material_info& out ) {

	out = material_info ( );

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document document;

	if ( !find_resource_block ( data, size, "DATA", offset, length ) || !parse_kv3 ( data + offset, length, document ) )
		return false;

	out.name.set ( kv3_string ( document, 0, L"m_materialName" ) );
	out.shader.set ( kv3_string ( document, 0, L"m_shaderName" ) );

	const wchar_t* lists [ 5 ] = { L"m_intParams", L"m_floatParams", L"m_vectorParams", L"m_textureParams", L"m_stringAttributes" };
	const wchar_t* values [ 5 ] = { L"m_nValue", L"m_flValue", L"m_value", L"m_pValue", L"m_value" };

	for ( int32_t kind = 0; kind < 5; kind++ ) {

		int32_t list = kv3_child ( document, 0, lists [ kind ] );

		for ( int32_t i = 0; i < kv3_count ( document, list ); i++ ) {

			int32_t item = kv3_element ( document, list, i );
			int32_t value = kv3_child ( document, item, values [ kind ] );
			material_param& made = out.params.emplace ( );
			base::writer text;

			made.kind = kind;
			made.name.set ( kv3_string ( document, item, L"m_name" ) );

			if ( kind == material_param_int )
				text.number ( kv3_integer ( document, value, nullptr, 0 ) );
			else if ( kind == material_param_float )
				text.fixed ( kv3_real ( document, value, nullptr, 0.0 ), 4 );
			else if ( kind == material_param_vector )
				material_vector_text ( document, value, text );
			else
				text.add ( kv3_string ( document, value, nullptr ) );

			made.value.set ( text.text ( ) );

		}

	}

	int32_t int_attributes = kv3_child ( document, 0, L"m_intAttributes" );
	int32_t float_attributes = kv3_child ( document, 0, L"m_floatAttributes" );

	for ( int32_t i = 0; i < kv3_count ( document, int_attributes ); i++ ) {

		int32_t item = kv3_element ( document, int_attributes, i );
		material_param& made = out.params.emplace ( );

		made.kind = material_param_attribute;
		made.name.set ( kv3_string ( document, item, L"m_name" ) );
		made.value.set ( base::writer ( ).number ( kv3_integer ( document, item, L"m_nValue", 0 ) ).text ( ) );

	}

	for ( int32_t i = 0; i < kv3_count ( document, float_attributes ); i++ ) {

		int32_t item = kv3_element ( document, float_attributes, i );
		material_param& made = out.params.emplace ( );

		made.kind = material_param_attribute;
		made.name.set ( kv3_string ( document, item, L"m_name" ) );
		made.value.set ( base::writer ( ).fixed ( kv3_real ( document, item, L"m_flValue", 0.0 ), 4 ).text ( ) );

	}

	return !out.shader.empty ( );

}