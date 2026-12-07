#include "assets/particle_schema/particle_schema.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

const wchar_t* const assets::schema_section_keys [ schema_section_count ] = { L"m_PreEmissionOperators", L"m_Emitters", L"m_Initializers", L"m_Operators", L"m_Renderers" };

const wchar_t* const assets::schema_section_names [ schema_section_count ] = { L"pre_emission", L"emitter", L"initializer", L"operator", L"renderer" };

const wchar_t* const assets::schema_category_titles [ static_cast < int32_t > ( schema_category::COUNT ) ] = { L"Emission", L"Position and shape", L"Velocity", L"Lifetime", L"Size", L"Color and alpha", L"Rotation", L"Sequences and sheets", L"Movement and forces", L"Collision and limits", L"Control points", L"Remap and attributes", L"Children and events", L"Rendering", L"Other" };

const assets::schema_rule assets::schema_float_rules [ schema_float_rule_count ] = {

	{ L"PF_TYPE_LITERAL", L"m_flLiteralValue" },
	{ L"PF_TYPE_RANDOM_UNIFORM", L"m_flRandomMin,m_flRandomMax,m_bHasRandomSignFlip,m_nRandomSeed,m_nRandomMode" },
	{ L"PF_TYPE_RANDOM_BIASED", L"m_flRandomMin,m_flRandomMax,m_bHasRandomSignFlip,m_nRandomSeed,m_nRandomMode,m_nBiasType,m_flBiasParameter" },
	{ L"DETAIL_LEVEL", L"m_flLOD0,m_flLOD1,m_flLOD2,m_flLOD3" },
	{ L"PARTICLE_NOISE", L"m_flNoiseOutputMin,m_flNoiseOutputMax,m_flNoiseScale,m_vecNoiseOffsetRate,m_flNoiseOffset,m_nNoiseOctaves,m_nNoiseTurbulence,m_nNoiseType,m_nNoiseModifier,m_flNoiseTurbulenceScale,m_flNoiseTurbulenceMix" },
	{ L"_FLOAT", L"m_nScalarAttribute,m_nMapType,*map" },
	{ L"VECTOR_COMPONENT", L"m_nVectorAttribute,m_nVectorComponent,m_nMapType,*map" },
	{ L"CONTROL_POINT", L"m_nControlPoint,m_nVectorComponent,m_nMapType,*map" },
	{ L"PF_TYPE_", L"m_nMapType,*map" }

};

const assets::schema_rule assets::schema_map_rules [ schema_map_rule_count ] = {

	{ L"PF_MAP_TYPE_DIRECT", L"" },
	{ L"PF_MAP_TYPE_MULT", L"m_flMultFactor" },
	{ L"PF_MAP_TYPE_REMAP_BIASED", L"m_nInputMode,m_flInput0,m_flInput1,m_flOutput0,m_flOutput1,m_nBiasType,m_flBiasParameter" },
	{ L"PF_MAP_TYPE_REMAP", L"m_nInputMode,m_flInput0,m_flInput1,m_flOutput0,m_flOutput1" },
	{ L"PF_MAP_TYPE_CURVE", L"m_nInputMode,m_Curve" },
	{ L"PF_MAP_TYPE_NOTCHED", L"m_nInputMode,m_flInput0,m_flInput1,m_flNotchedRangeMin,m_flNotchedRangeMax,m_flNotchedOutputOutside,m_flNotchedOutputInside" }

};

const assets::schema_rule assets::schema_vector_rules [ schema_vector_rule_count ] = {

	{ L"PVEC_TYPE_LITERAL_COLOR", L"m_LiteralColor" },
	{ L"PVEC_TYPE_LITERAL", L"m_vLiteralValue" },
	{ L"PVEC_TYPE_CP_VALUE", L"m_nControlPoint" },
	{ L"PVEC_TYPE_CP_RELATIVE", L"m_nControlPoint,m_vCPValueScale,m_vCPRelativePosition,m_vCPRelativeDir" },
	{ L"PVEC_TYPE_FLOAT_COMPONENTS", L"m_FloatComponentX,m_FloatComponentY,m_FloatComponentZ" },
	{ L"PVEC_TYPE_FLOAT_INTERP_GRADIENT", L"m_FloatInterp,m_flInterpInput0,m_flInterpInput1,m_Gradient" },
	{ L"PVEC_TYPE_FLOAT_INTERP", L"m_FloatInterp,m_flInterpInput0,m_flInterpInput1,m_vInterpOutput0,m_vInterpOutput1" },
	{ L"PVEC_TYPE_RANDOM_UNIFORM", L"m_vRandomMin,m_vRandomMax" },
	{ L"PVEC_TYPE_PARTICLE_VECTOR", L"m_nVectorAttribute,m_vVectorAttributeScale" }

};

void assets::schema_friendly ( const wchar_t* name, base::writer& out ) {

	if ( !name || !*name )
		return;

	if ( base::same_text ( name, L"CParticleSystemDefinition" ) ) {

		out.add ( L"System" );

		return;

	}

	if ( base::same_text ( name, L"ParticleChildrenInfo_t" ) ) {

		out.add ( L"Child" );

		return;

	}

	int32_t length = base::text_length ( name );

	if ( base::starts_with ( name, length, L"C_INIT_" ) )
		name += 7;
	else if ( base::starts_with ( name, length, L"C_OP_" ) )
		name += 5;
	else if ( base::starts_with ( name, length, L"C_" ) )
		name += 2;

	auto upper = [ ] ( wchar_t c ) { return c >= L'A' && c <= L'Z'; };
	auto lower = [ ] ( wchar_t c ) { return c >= L'a' && c <= L'z'; };
	auto digit = [ ] ( wchar_t c ) { return c >= L'0' && c <= L'9'; };

	for ( const wchar_t* at = name; *at; at++ ) {

		if ( *at == L'_' ) {

			out.add ( L' ' );

			continue;

		}

		if ( at > name && at [ -1 ] != L'_' ) {

			bool plural = at [ 1 ] == L's' && !lower ( at [ 2 ] );
			bool split = upper ( *at ) && ( lower ( at [ -1 ] ) || digit ( at [ -1 ] ) || ( upper ( at [ -1 ] ) && lower ( at [ 1 ] ) && !plural ) );

			split = split || ( digit ( *at ) && lower ( at [ -1 ] ) );

			if ( split )
				out.add ( L' ' );

		}

		out.add ( *at );

	}

}

void assets::schema_label ( const wchar_t* key, base::writer& out ) {

	if ( !key )
		return;

	if ( key [ 0 ] == L'm' && key [ 1 ] == L'_' ) {

		const wchar_t* rest = key + 2;
		const wchar_t* at = rest;

		while ( *at >= L'a' && *at <= L'z' )
			at++;

		key = *at >= L'A' && *at <= L'Z' && at - rest <= 3 ? at : rest;

	}

	base::writer words;

	schema_friendly ( key, words );

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		wchar_t c = words.text ( ) [ i ];

		out.add ( i == 0 && c >= L'a' && c <= L'z' ? static_cast < wchar_t > ( c - 32 ) : c );

	}

}

assets::schema_category assets::schema_category_of ( const wchar_t* name, const wchar_t* section ) {

	if ( base::same_text ( section, L"renderer" ) )
		return schema_category::RENDER;

	if ( base::same_text ( section, L"emitter" ) )
		return schema_category::EMIT;

	if ( base::same_text ( section, L"child" ) )
		return schema_category::CHILDREN;

	if ( base::same_text ( section, L"system" ) || base::same_text ( section, L"input" ) )
		return schema_category::OTHER;

	const wchar_t* words [ ] = {
		L"Lifetime,LifeTime,Decay,StopAfter,EndCap,Life,Restart",
		L"Child,Event,Parent",
		L"ControlPoint,CP,Cp",
		L"Color,Alpha,Fade,Tint,pointLight",
		L"Radius,Scale,Size,Length",
		L"Rotation,Roll,Yaw,Spin,Orient",
		L"Sequence,Sheet,Frame",
		L"Velocity,Speed",
		L"Movement,Gravity,Drag,Force,Attract,Twist,Vortex,Noise,Wind,Turbulence,Pull,Move,Spring",
		L"Collision,Constrain,Clamp,Bounds,Distance,Plane,Collide,Cull,Limit",
		L"Create,Position,Within,Offset,Snapshot,Point,Ring,Sphere,Box,Path,Model,Hitbox,Bone",
		L"Remap,Set,Init,Lerp,Ramp,Oscillate,Float,Vector,Attribute,Copy,Difference"
	};

	const schema_category order [ ] = { schema_category::LIFETIME, schema_category::CHILDREN, schema_category::CONTROL_POINTS, schema_category::COLOR, schema_category::SIZE, schema_category::ROTATION, schema_category::SEQUENCE, schema_category::VELOCITY, schema_category::MOVEMENT, schema_category::CONSTRAINTS, schema_category::POSITION, schema_category::REMAP };

	base::writer bare;

	schema_friendly ( name, bare );

	base::writer joined;

	for ( const wchar_t* at = bare.text ( ); *at; at++ )
		if ( *at != L' ' )
			joined.add ( *at );

	for ( int32_t i = 0; i < 12; i++ ) {

		const wchar_t* list = words [ i ];

		while ( *list ) {

			base::writer word;

			while ( *list && *list != L',' )
				word.add ( *list++ );

			if ( *list == L',' )
				list++;

			bool found = false;
			int32_t size = word.size ( );

			for ( const wchar_t* at = joined.text ( ); *at && !found; at++ )
				found = base::starts_with ( at, base::text_length ( at ), word.text ( ) ) && ( size > 2 || !( at [ size ] >= L'a' && at [ size ] <= L'z' ) );

			if ( found )
				return order [ i ];

		}

	}

	return schema_category::OTHER;

}

assets::schema_type assets::schema_type_named ( const wchar_t* text, int32_t& size ) {

	size = 0;

	if ( !text )
		return schema_type::RAW;

	if ( base::starts_with ( text, base::text_length ( text ), L"vector" ) && text [ 6 ] ) {

		size = text [ 6 ] - L'0';

		return schema_type::VECTOR;

	}

	const wchar_t* names [ ] = { L"raw", L"bool", L"int", L"float", L"enum", L"string", L"resource", L"vector", L"color", L"float_input", L"vector_input", L"object", L"array" };

	for ( int32_t i = 0; i < 13; i++ )
		if ( base::same_text ( text, names [ i ] ) )
			return static_cast < schema_type > ( i );

	return schema_type::RAW;

}

bool assets::schema_parse ( const uint8_t* data, uint64_t size, particle_schema& out ) {

	out = particle_schema ( );

	if ( !data || !size )
		return false;

	base::list < wchar_t > line;
	base::list < base::text > fields;
	uint64_t at = 0;

	while ( at < size ) {

		uint64_t end = at;

		while ( end < size && data [ end ] != '\n' )
			end++;

		int32_t length = static_cast < int32_t > ( end - at );

		line.resize ( static_cast < size_t > ( length + 1 ) );

		int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( data + at ), length, line.data ( ), length + 1 );

		made = made < 0 ? 0 : made;
		line [ static_cast < size_t > ( made ) ] = 0;

		if ( made && line [ static_cast < size_t > ( made - 1 ) ] == L'\r' )
			line [ static_cast < size_t > ( made - 1 ) ] = 0;

		for ( int32_t i = 0; i < made; i++ )
			if ( line [ static_cast < size_t > ( i ) ] == L'\x2212' )
				line [ static_cast < size_t > ( i ) ] = L'-';

		at = end + 1;
		fields.clear ( );

		base::writer field;

		for ( const wchar_t* c = line.data ( ); ; c++ ) {

			if ( !*c || *c == L'\t' ) {

				fields.push ( base::text ( field.text ( ) ) );
				field = base::writer ( );

				if ( !*c )
					break;

				continue;

			}

			field.add ( *c );

		}

		const wchar_t* kind = fields [ 0 ].get ( ) ? fields [ 0 ].get ( ) : L"";

		if ( base::same_text ( kind, L"S" ) && fields.count ( ) >= 2 ) {

			int64_t systems = 0;

			base::parse_integer ( fields [ 1 ].get ( ), systems );
			out.systems = static_cast < int32_t > ( systems );

		} else if ( base::same_text ( kind, L"C" ) && fields.count ( ) >= 4 ) {

			schema_class& owner = out.classes.emplace ( );
			int64_t uses = 0;
			base::writer friendly;

			owner.name = fields [ 1 ];
			owner.section = fields [ 2 ];
			base::parse_integer ( fields [ 3 ].get ( ), uses );
			owner.uses = static_cast < int32_t > ( uses );
			schema_friendly ( owner.name.get ( ), friendly );
			owner.friendly = base::text ( friendly.text ( ) );
			owner.category = schema_category_of ( owner.name.get ( ), owner.section.get ( ) );

		} else if ( base::same_text ( kind, L"P" ) && fields.count ( ) >= 8 && !out.classes.empty ( ) ) {

			schema_param& param = out.classes [ static_cast < size_t > ( out.classes.count ( ) - 1 ) ].params.emplace ( );
			int64_t count = 0;
			base::writer label;

			param.key = fields [ 1 ];
			param.type = schema_type_named ( fields [ 2 ].get ( ), param.size );
			base::parse_integer ( fields [ 3 ].get ( ), count );
			param.count = static_cast < int32_t > ( count );
			param.fallback = fields [ 4 ];
			schema_label ( param.key.get ( ), label );
			param.label = base::text ( label.text ( ) );

			if ( fields [ 5 ].get ( ) && *fields [ 5 ].get ( ) ) {

				param.ranged = true;
				base::parse_real ( fields [ 5 ].get ( ), param.low );
				base::parse_real ( fields [ 6 ].get ( ), param.high );

			}

			base::writer option;

			for ( const wchar_t* c = fields [ 7 ].get ( ) ? fields [ 7 ].get ( ) : L""; ; c++ ) {

				if ( !*c || *c == L',' ) {

					if ( option.size ( ) )
						param.options.push ( base::text ( option.text ( ) ) );

					option = base::writer ( );

					if ( !*c )
						break;

					continue;

				}

				option.add ( *c );

			}

		}

	}

	return !out.classes.empty ( );

}

void assets::schema_add_help ( const uint8_t* data, uint64_t size, particle_schema& schema ) {

	uint64_t at = 0;
	base::list < wchar_t > line;

	while ( data && at < size ) {

		uint64_t end = at;

		while ( end < size && data [ end ] != '\n' )
			end++;

		int32_t length = static_cast < int32_t > ( end - at );

		line.resize ( static_cast < size_t > ( length + 1 ) );

		int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( data + at ), length, line.data ( ), length + 1 );

		made = made < 0 ? 0 : made;
		line [ static_cast < size_t > ( made ) ] = 0;

		if ( made && line [ static_cast < size_t > ( made - 1 ) ] == L'\r' )
			line [ static_cast < size_t > ( made - 1 ) ] = 0;

		at = end + 1;

		base::writer name;
		const wchar_t* c = line.data ( );

		while ( *c && *c != L'\t' )
			name.add ( *c++ );

		if ( *c != L'\t' )
			continue;

		if ( base::same_text ( name.text ( ), L"param" ) ) {

			base::writer parts [ 4 ];
			int32_t part = 0;

			for ( c++; *c && part < 4; c++ ) {

				if ( *c == L'\t' ) {

					part++;

					continue;

				}

				parts [ part ].add ( *c );

			}

			for ( schema_class& owner : schema.classes ) {

				if ( !base::same_text ( owner.name.get ( ), parts [ 0 ].text ( ) ) || schema_find_param ( &owner, parts [ 1 ].text ( ) ) )
					continue;

				schema_param& made = owner.params.emplace ( );
				base::writer label;

				made.key = base::text ( parts [ 1 ].text ( ) );
				made.type = schema_type_named ( parts [ 2 ].text ( ), made.size );
				made.fallback = base::text ( parts [ 3 ].text ( ) );
				schema_label ( made.key.get ( ), label );
				made.label = base::text ( label.text ( ) );

			}

			continue;

		}

		if ( base::same_text ( name.text ( ), L"option" ) ) {

			base::writer key;

			c++;

			while ( *c && *c != L'\t' )
				key.add ( *c++ );

			if ( *c != L'\t' )
				continue;

			c++;

			for ( schema_class& owner : schema.classes ) {

				for ( schema_param& param : owner.params ) {

					if ( !base::same_text ( param.key.get ( ), key.text ( ) ) )
						continue;

					bool known = false;

					for ( const base::text& option : param.options )
						known = known || base::same_text ( option.get ( ), c );

					if ( !known )
						param.options.push ( base::text ( c ) );

					param.type = schema_type::ENUM;

				}

			}

			continue;

		}

		for ( schema_class& owner : schema.classes )
			if ( base::same_text ( owner.name.get ( ), name.text ( ) ) )
				owner.help = base::text ( c + 1 );

	}

	for ( schema_class& owner : schema.classes ) {

		if ( owner.help.get ( ) && *owner.help.get ( ) )
			continue;

		base::writer made;
		const wchar_t* role = base::same_text ( owner.section.get ( ), L"emitter" ) ? L"Emitter" : base::same_text ( owner.section.get ( ), L"initializer" ) ? L"Initializer" : base::same_text ( owner.section.get ( ), L"renderer" ) ? L"Renderer" : base::same_text ( owner.section.get ( ), L"pre_emission" ) ? L"Pre-emission operator" : L"Operator";

		made.add ( role ).add ( L" in " );

		const wchar_t* title = schema_category_titles [ static_cast < int32_t > ( owner.category ) ];

		for ( const wchar_t* t = title; *t; t++ )
			made.add ( t == title && *t >= L'A' && *t <= L'Z' ? static_cast < wchar_t > ( *t + 32 ) : *t );

		made.add ( L", used " ).number ( owner.uses ).add ( owner.uses == 1 ? L" time" : L" times" ).add ( L" in the game's particles." );
		owner.help = base::text ( made.text ( ) );

	}

}

const assets::schema_class* assets::schema_find ( const particle_schema& schema, const wchar_t* name ) {

	if ( !name )
		return nullptr;

	for ( const schema_class& owner : schema.classes )
		if ( base::same_text ( owner.name.get ( ), name ) )
			return &owner;

	return nullptr;

}

const assets::schema_param* assets::schema_find_param ( const schema_class* owner, const wchar_t* key ) {

	if ( !owner || !key )
		return nullptr;

	for ( const schema_param& param : owner->params )
		if ( base::same_text ( param.key.get ( ), key ) )
			return &param;

	return nullptr;

}

int32_t assets::schema_section_index ( const wchar_t* section ) {

	for ( int32_t i = 0; i < schema_section_count; i++ )
		if ( base::same_text ( schema_section_names [ i ], section ) )
			return i;

	return -1;

}

bool assets::schema_key_listed ( const wchar_t* keys, const wchar_t* key ) {

	int32_t length = base::text_length ( key );

	for ( const wchar_t* at = keys; at && *at; ) {

		const wchar_t* end = at;

		while ( *end && *end != L',' )
			end++;

		if ( end - at == length && base::starts_with ( at, length, key ) )
			return true;

		at = *end ? end + 1 : end;

	}

	return false;

}

bool assets::schema_addable ( const schema_param& param ) {

	switch ( param.type ) {

		case schema_type::BOOL:
		case schema_type::INT:
		case schema_type::FLOAT:
		case schema_type::ENUM:
		case schema_type::STRING:
		case schema_type::RESOURCE:
		case schema_type::VECTOR:
		case schema_type::COLOR:
			return true;

		default:
			return false;

	}

}

int32_t assets::schema_add_value ( kv3_tree& tree, int32_t parent, const schema_param& param ) {

	if ( !schema_addable ( param ) || parent < 0 || parent >= tree.items.count ( ) )
		return -1;

	const wchar_t* fallback = param.fallback.get ( ) ? param.fallback.get ( ) : L"";

	switch ( param.type ) {

		case schema_type::BOOL: {

			int32_t made = tree_add ( tree, parent, -1, kv3_kind::BOOLEAN, param.key.get ( ) );

			tree_set_bool ( tree, made, base::same_text ( fallback, L"true" ) );

			return made;

		}

		case schema_type::INT:
		case schema_type::FLOAT: {

			int32_t made = tree_add ( tree, parent, -1, param.type == schema_type::INT ? kv3_kind::INTEGER : kv3_kind::REAL, param.key.get ( ) );
			double value = 0.0;
			double parsed = 0.0;

			if ( base::parse_real ( fallback, parsed ) )
				value = parsed;

			tree_set_number ( tree, made, value );

			return made;

		}

		case schema_type::VECTOR:
		case schema_type::COLOR: {

			int32_t made = tree_add ( tree, parent, -1, kv3_kind::ARRAY, param.key.get ( ) );
			int32_t parts = param.type == schema_type::COLOR ? 4 : ( param.size > 0 ? param.size : 3 );
			const wchar_t* at = fallback;

			for ( int32_t i = 0; i < parts; i++ ) {

				base::writer word;

				while ( *at == L' ' )
					at++;

				while ( *at && *at != L' ' )
					word.add ( *at++ );

				double value = param.type == schema_type::COLOR ? 255.0 : 0.0;
				double parsed = 0.0;

				if ( word.size ( ) && base::parse_real ( word.text ( ), parsed ) )
					value = parsed;

				tree_set_number ( tree, tree_add ( tree, made, -1, param.type == schema_type::COLOR ? kv3_kind::INTEGER : kv3_kind::REAL, nullptr ), value );

			}

			return made;

		}

		default: {

			int32_t made = tree_add ( tree, parent, -1, kv3_kind::STRING, param.key.get ( ) );
			const wchar_t* text = fallback;

			if ( !*text && !param.options.empty ( ) )
				text = param.options [ 0 ].get ( );

			tree_set_string ( tree, made, text );

			return made;

		}

	}

}

void assets::schema_enum_text ( const wchar_t* value, const schema_param* param, base::writer& out ) {

	if ( !value )
		return;

	int32_t length = base::text_length ( value );
	int32_t prefix = 0;
	int32_t others = 0;

	if ( param ) {

		prefix = length;

		for ( const base::text& option : param->options ) {

			const wchar_t* other = option.get ( );

			if ( !other || base::same_text ( other, value ) )
				continue;

			int32_t same = 0;

			while ( same < prefix && other [ same ] && other [ same ] == value [ same ] )
				same++;

			prefix = same;
			others++;

		}

		while ( prefix > 0 && value [ prefix - 1 ] != L'_' )
			prefix--;

	}

	if ( !others ) {

		prefix = 0;

		int32_t cuts = 0;

		for ( int32_t i = length - 1; i > 0; i-- )
			if ( value [ i ] == L'_' && ++cuts == 1 )
				prefix = i + 1;

	}

	bool start = true;

	for ( const wchar_t* at = value + prefix; *at; at++ ) {

		wchar_t c = *at;

		if ( c == L'_' ) {

			out.add ( L' ' );

			continue;

		}

		if ( !start && c >= L'A' && c <= L'Z' )
			c = static_cast < wchar_t > ( c + 32 );

		out.add ( c );
		start = false;

	}

}

bool assets::schema_input_visible ( const kv3_tree& tree, int32_t input, const wchar_t* key ) {

	if ( base::same_text ( key, L"m_nType" ) )
		return true;

	const wchar_t* type = tree_string ( tree, input, L"m_nType" );

	if ( !type || !*type )
		return true;

	bool vector = base::starts_with ( type, base::text_length ( type ), L"PVEC_TYPE" );
	const schema_rule* rules = vector ? schema_vector_rules : schema_float_rules;
	int32_t count = vector ? schema_vector_rule_count : schema_float_rule_count;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !base::contains_folded ( type, rules [ i ].type ) )
			continue;

		if ( schema_key_listed ( rules [ i ].keys, key ) )
			return true;

		if ( !schema_key_listed ( rules [ i ].keys, L"*map" ) )
			return false;

		const wchar_t* map = tree_string ( tree, input, L"m_nMapType" );

		for ( int32_t m = 0; map && m < schema_map_rule_count; m++ )
			if ( base::contains_folded ( map, schema_map_rules [ m ].type ) )
				return schema_key_listed ( schema_map_rules [ m ].keys, key );

		return false;

	}

	return true;

}