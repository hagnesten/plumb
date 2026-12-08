#include "assets/dmx_anim/dmx_anim.h"
#include "assets/dmx_model/dmx_model.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void assets::motion_to_dmx ( const base::list < base::text >& names, const base::list < int32_t >& parents, const base::list < nm_transform >& poses, int32_t frames, float step, const wchar_t* name, dmx_document& out ) {

	out = dmx_document ( );
	out.format = base::text ( L"model" );
	out.format_version = 18;

	int32_t count = names.count ( );

	if ( count <= 0 || frames <= 0 || parents.count ( ) != count || poses.count ( ) < frames * count )
		return;

	auto attribute = [ ] ( const wchar_t* label, dmx_kind kind, bool array ) {

		dmx_attribute made;

		made.name = base::text ( label );
		made.kind = kind;
		made.array = array;

		return made;

	};

	auto element_attribute = [ & ] ( const wchar_t* label, int32_t target ) {

		dmx_attribute made = attribute ( label, dmx_kind::ELEMENT, false );

		made.elements.push ( target );

		return made;

	};

	auto attach = [ & ] ( int32_t element, dmx_attribute&& value ) {

		out.elements [ static_cast < size_t > ( element ) ].attributes.push ( static_cast < dmx_attribute&& > ( value ) );

	};

	auto number_attribute = [ & ] ( const wchar_t* label, dmx_kind kind, double value ) {

		dmx_attribute made = attribute ( label, kind, false );

		made.numbers.push ( value );

		return made;

	};

	const wchar_t* title = name && *name ? name : L"clip";
	int32_t root = dmx_add_element ( out, L"DmElement", L"root" );
	int32_t model = dmx_add_element ( out, L"DmeModel", title );
	int32_t list = dmx_add_element ( out, L"DmeAnimationList", L"animationList" );
	int32_t clip = dmx_add_element ( out, L"DmeChannelsClip", title );
	int32_t frame = dmx_add_element ( out, L"DmeTimeFrame", L"timeFrame" );
	base::list < int32_t > joints;
	base::list < int32_t > transforms;
	base::list < dmx_attribute > joint_children;
	dmx_attribute model_children = attribute ( L"children", dmx_kind::ELEMENT, true );
	dmx_attribute joint_list = attribute ( L"jointList", dmx_kind::ELEMENT, true );
	dmx_attribute channels = attribute ( L"channels", dmx_kind::ELEMENT, true );
	dmx_attribute animations = attribute ( L"animations", dmx_kind::ELEMENT, true );

	attach ( root, element_attribute ( L"skeleton", model ) );
	attach ( root, element_attribute ( L"model", model ) );
	attach ( root, element_attribute ( L"animationList", list ) );

	for ( int32_t b = 0; b < count; b++ ) {

		const nm_transform& rest = poses [ static_cast < size_t > ( b ) ];
		int32_t joint = dmx_add_element ( out, L"DmeJoint", names [ static_cast < size_t > ( b ) ].get ( ) );
		int32_t transform = dmx_add_element ( out, L"DmeTransform", names [ static_cast < size_t > ( b ) ].get ( ) );
		dmx_attribute position = attribute ( L"position", dmx_kind::VECTOR3, false );
		dmx_attribute orientation = attribute ( L"orientation", dmx_kind::QUATERNION, false );

		for ( int32_t k = 0; k < 3; k++ )
			position.numbers.push ( rest.translation [ k ] );

		for ( int32_t k = 0; k < 4; k++ )
			orientation.numbers.push ( rest.rotation [ k ] );

		attach ( transform, static_cast < dmx_attribute&& > ( position ) );
		attach ( transform, static_cast < dmx_attribute&& > ( orientation ) );
		attach ( joint, element_attribute ( L"transform", transform ) );
		joints.push ( joint );
		transforms.push ( transform );
		joint_children.push ( attribute ( L"children", dmx_kind::ELEMENT, true ) );

	}

	for ( int32_t b = 0; b < count; b++ ) {

		int32_t parent = parents [ static_cast < size_t > ( b ) ];

		joint_list.elements.push ( joints [ static_cast < size_t > ( b ) ] );

		if ( parent >= 0 && parent < count && parent != b )
			joint_children [ static_cast < size_t > ( parent ) ].elements.push ( joints [ static_cast < size_t > ( b ) ] );
		else
			model_children.elements.push ( joints [ static_cast < size_t > ( b ) ] );

	}

	for ( int32_t b = 0; b < count; b++ )
		attach ( joints [ static_cast < size_t > ( b ) ], static_cast < dmx_attribute&& > ( joint_children [ static_cast < size_t > ( b ) ] ) );

	attach ( model, static_cast < dmx_attribute&& > ( model_children ) );
	attach ( model, static_cast < dmx_attribute&& > ( joint_list ) );

	for ( int32_t b = 0; b < count; b++ )
		for ( int32_t kind = 0; kind < 2; kind++ ) {

			base::writer channel_name;

			channel_name.add ( names [ static_cast < size_t > ( b ) ].get ( ) ).add ( kind ? L"_o" : L"_p" );

			int32_t channel = dmx_add_element ( out, L"DmeChannel", channel_name.text ( ) );
			int32_t log = dmx_add_element ( out, kind ? L"DmeQuaternionLog" : L"DmeVector3Log", L"log" );
			int32_t layer = dmx_add_element ( out, kind ? L"DmeQuaternionLogLayer" : L"DmeVector3LogLayer", L"layer" );
			dmx_attribute target = attribute ( L"toAttribute", dmx_kind::STRING, false );
			dmx_attribute layers = attribute ( L"layers", dmx_kind::ELEMENT, true );
			dmx_attribute times = attribute ( L"times", dmx_kind::TIME, true );
			dmx_attribute values = attribute ( L"values", kind ? dmx_kind::QUATERNION : dmx_kind::VECTOR3, true );

			target.strings.push ( base::text ( kind ? L"orientation" : L"position" ) );

			for ( int32_t f = 0; f < frames; f++ ) {

				const nm_transform& pose = poses [ static_cast < size_t > ( f * count + b ) ];

				times.numbers.push ( static_cast < double > ( static_cast < float > ( f ) * step ) );

				if ( kind )
					for ( int32_t k = 0; k < 4; k++ )
						values.numbers.push ( pose.rotation [ k ] );
				else
					for ( int32_t k = 0; k < 3; k++ )
						values.numbers.push ( pose.translation [ k ] );

			}

			layers.elements.push ( layer );
			attach ( layer, static_cast < dmx_attribute&& > ( times ) );
			attach ( layer, attribute ( L"curvetypes", dmx_kind::INTEGER, true ) );
			attach ( layer, static_cast < dmx_attribute&& > ( values ) );
			attach ( log, static_cast < dmx_attribute&& > ( layers ) );
			attach ( channel, element_attribute ( L"toElement", transforms [ static_cast < size_t > ( b ) ] ) );
			attach ( channel, static_cast < dmx_attribute&& > ( target ) );
			attach ( channel, number_attribute ( L"mode", dmx_kind::INTEGER, 3.0 ) );
			attach ( channel, element_attribute ( L"log", log ) );
			channels.elements.push ( channel );

		}

	attach ( frame, number_attribute ( L"start", dmx_kind::TIME, 0.0 ) );
	attach ( frame, number_attribute ( L"duration", dmx_kind::TIME, static_cast < double > ( static_cast < float > ( frames - 1 ) * step ) ) );
	attach ( frame, number_attribute ( L"offset", dmx_kind::TIME, 0.0 ) );
	attach ( frame, number_attribute ( L"scale", dmx_kind::REAL, 1.0 ) );
	attach ( clip, element_attribute ( L"timeFrame", frame ) );
	attach ( clip, number_attribute ( L"frameRate", dmx_kind::INTEGER, static_cast < double > ( static_cast < int32_t > ( 1.0f / step + 0.5f ) ) ) );
	attach ( clip, static_cast < dmx_attribute&& > ( channels ) );
	animations.elements.push ( clip );
	attach ( list, static_cast < dmx_attribute&& > ( animations ) );

}

bool assets::read_dmx_motion ( const dmx_document& doc, int32_t animation, float step, key_motion& out, base::text& problem ) {

	out = key_motion ( );

	int32_t model = -1;
	int32_t clip = -1;
	int32_t clips = 0;

	for ( int32_t e = 0; e < doc.elements.count ( ); e++ ) {

		const dmx_element& element = doc.elements [ static_cast < size_t > ( e ) ];

		if ( model < 0 && base::same_text ( element.type.get ( ), L"DmeModel" ) && dmx_find ( element, L"jointList" ) )
			model = e;

		if ( base::same_text ( element.type.get ( ), L"DmeChannelsClip" ) ) {

			if ( clips == animation )
				clip = e;

			clips++;

		}

	}

	out.animations = clips;

	base::list < int32_t > joints;
	base::list < float > worlds;

	if ( !dmx_joint_worlds ( doc, model, joints, out.parents, worlds ) || joints.empty ( ) ) {

		problem.set ( L"the file has no skeleton" );

		return false;

	}

	if ( clip < 0 || step <= 0.0f ) {

		problem.set ( clips ? L"the file has no animation with that number" : L"the file has no animation" );

		return false;

	}

	base::list < nm_transform > rest;
	base::list < int32_t > transforms;

	for ( int32_t joint : joints ) {

		const dmx_element& element = doc.elements [ static_cast < size_t > ( joint ) ];
		int32_t transform = dmx_element_ref ( doc, element, L"transform" );
		nm_transform pose;

		if ( transform >= 0 ) {

			const dmx_attribute* position = dmx_find ( doc.elements [ static_cast < size_t > ( transform ) ], L"position" );
			const dmx_attribute* orientation = dmx_find ( doc.elements [ static_cast < size_t > ( transform ) ], L"orientation" );

			for ( int32_t k = 0; position && k < 3 && k < position->numbers.count ( ); k++ )
				pose.translation [ k ] = static_cast < float > ( position->numbers [ static_cast < size_t > ( k ) ] );

			for ( int32_t k = 0; orientation && orientation->numbers.count ( ) == 4 && k < 4; k++ )
				pose.rotation [ k ] = static_cast < float > ( orientation->numbers [ static_cast < size_t > ( k ) ] );

		}

		out.names.push ( element.name );
		transforms.push ( transform );
		rest.push ( pose );

	}

	const dmx_attribute* channels = dmx_find ( doc.elements [ static_cast < size_t > ( clip ) ], L"channels" );
	base::list < key_channel > read;

	for ( int32_t c = 0; channels && c < channels->elements.count ( ); c++ ) {

		int32_t at = channels->elements [ static_cast < size_t > ( c ) ];

		if ( at < 0 || at >= doc.elements.count ( ) )
			continue;

		const dmx_element& channel = doc.elements [ static_cast < size_t > ( at ) ];
		int32_t target = dmx_element_ref ( doc, channel, L"toElement" );
		const wchar_t* what = dmx_string ( channel, L"toAttribute" );
		int32_t kind = what && base::same_text ( what, L"position" ) ? key_path_translation : what && base::same_text ( what, L"orientation" ) ? key_path_rotation : 0;
		int32_t node = -1;

		for ( int32_t j = 0; j < transforms.count ( ) && node < 0 && target >= 0; j++ )
			if ( transforms [ static_cast < size_t > ( j ) ] == target )
				node = j;

		int32_t log = dmx_element_ref ( doc, channel, L"log" );
		const dmx_attribute* layers = log >= 0 ? dmx_find ( doc.elements [ static_cast < size_t > ( log ) ], L"layers" ) : nullptr;
		int32_t layer = layers && !layers->elements.empty ( ) ? layers->elements [ 0 ] : -1;

		if ( !kind || node < 0 || layer < 0 || layer >= doc.elements.count ( ) )
			continue;

		const dmx_attribute* times = dmx_find ( doc.elements [ static_cast < size_t > ( layer ) ], L"times" );
		const dmx_attribute* values = dmx_find ( doc.elements [ static_cast < size_t > ( layer ) ], L"values" );
		key_channel made;

		made.node = node;
		made.path = kind;
		made.mode = key_mode_linear;
		made.width = kind == key_path_rotation ? 4 : 3;

		if ( !times || !values || times->numbers.empty ( ) || values->numbers.count ( ) != times->numbers.count ( ) * made.width ) {

			problem.set ( L"an animation log has the wrong size" );

			return false;

		}

		for ( double time : times->numbers )
			made.times.push ( static_cast < float > ( time ) );

		for ( double value : values->numbers )
			made.values.push ( static_cast < float > ( value ) );

		read.push ( static_cast < key_channel&& > ( made ) );

	}

	return bake_key_motion ( rest, read, step, out, problem );

}