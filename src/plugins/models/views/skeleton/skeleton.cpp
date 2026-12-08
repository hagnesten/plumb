#include "plugins/models/views/skeleton/skeleton.h"
#include "plugins/models/tools/skeleton/skeleton.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t models::parse_floats ( const wchar_t* text, float* out, int32_t room ) {

	int32_t count = 0;
	const wchar_t* at = text;

	while ( at && *at && count < room ) {

		wchar_t part [ 32 ] = { };
		int32_t n = 0;
		double value = 0.0;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			part [ n++ ] = *at++;

		if ( !part [ 0 ] || !base::parse_real ( part, value ) )
			break;

		out [ count++ ] = static_cast < float > ( value );

	}

	return count;

}

float models::editor::draw_bone_tools ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	const assets::outline_item& picked = model_outline [ static_cast < size_t > ( outline_pick ) ];
	base::text bone ( picked.name.get ( ) );

	auto row = [ & ] ( const char* id, const char* button_id, plugin::field& field, const wchar_t* caption, const wchar_t* hint, uint32_t icon, const wchar_t* tip ) {

		c.text ( caption, render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );

		math::rect area ( left, y + row_h + 2.0f, right - left - 30.0f, 24.0f );
		bool entered = text_field ( make_id ( id ), field, area, hint, icon, render::font::MONO );
		bool pressed = icon_button ( make_id ( button_id ), math::vec2 ( right - 12.0f, area.center ( ).y ), 22.0f, icons::CHECK, 11.0f, tip );

		y = area.bottom ( ) + 8.0f;

		return entered || pressed;

	};

	base::writer note;

	if ( row ( "model_bone_name", "model_bone_rename", model_bone_name_field, L"Rename everywhere it is used", L"new name", icons::EXPORT, L"Rename this bone in every block" ) && model_bone_name_field.text [ 0 ] ) {

		model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::RENAME ), bone.get ( ), model_bone_name_field.text, nullptr, 0, note );
		model_save_note = base::text ( note.text ( ) );

	}

	if ( row ( "model_bone_parent", "model_bone_reparent", model_bone_parent_field, L"Parent, keeping the world pose", L"parent bone, empty for root", icons::EXPORT, L"Move under this parent" ) ) {

		note.clear ( );
		model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::REPARENT ), bone.get ( ), model_bone_parent_field.text, nullptr, 0, note );
		model_save_note = base::text ( note.text ( ) );

	}

	if ( row ( "model_bone_pose", "model_bone_bind", model_bone_pose_field, L"Bind pose: x y z, then rotation in degrees", L"0 0 2 0 0 15", icons::EXPORT, L"Set the bind pose; the mesh stays at rest" ) ) {

		float values [ 6 ] = { };
		int32_t count = parse_floats ( model_bone_pose_field.text, values, 6 );

		note.clear ( );

		if ( count >= 3 ) {

			model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::BIND_POSE ), bone.get ( ), nullptr, values, count >= 6 ? 6 : 3, note );
			model_save_note = base::text ( note.text ( ) );

		}

	}

	c.text ( L"Add a child named in the first field, or remove", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left - 60.0f );

	if ( icon_button ( make_id ( "model_bone_add" ), math::vec2 ( right - 40.0f, y + row_h * 0.5f ), 22.0f, icons::ADD, 11.0f, L"Add a child bone with the name in the first field" ) && model_bone_name_field.text [ 0 ] ) {

		note.clear ( );
		model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::ADD ), model_bone_name_field.text, bone.get ( ), nullptr, 0, note );
		model_save_note = base::text ( note.text ( ) );

	}

	if ( icon_button ( make_id ( "model_bone_remove" ), math::vec2 ( right - 12.0f, y + row_h * 0.5f ), 22.0f, icons::REMOVE, 11.0f, L"Remove this bone; children keep their pose" ) ) {

		note.clear ( );
		model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::REMOVE ), bone.get ( ), nullptr, nullptr, 0, note );
		model_save_note = base::text ( note.text ( ) );

	}

	return y + row_h + 12.0f;

}

float models::editor::draw_attachment_tools ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	base::text name ( model_outline [ static_cast < size_t > ( outline_pick ) ].name.get ( ) );

	c.text ( L"Move this attachment: x y z on its bone", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );

	math::rect area ( left, y + row_h + 2.0f, right - left - 30.0f, 24.0f );
	bool entered = text_field ( make_id ( "model_attach_move" ), model_attach_field, area, L"0 0 1", icons::EXPORT, render::font::MONO );

	if ( icon_button ( make_id ( "model_attach_apply" ), math::vec2 ( right - 12.0f, area.center ( ).y ), 22.0f, icons::CHECK, 11.0f, L"Move as one undo step" ) || entered ) {

		float values [ 3 ] = { };
		base::writer note;

		if ( parse_floats ( model_attach_field.text, values, 3 ) == 3 ) {

			model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::ATTACH ), name.get ( ), nullptr, values, 3, note );
			model_save_note = base::text ( note.text ( ) );

		}

	}

	return area.bottom ( ) + 12.0f;

}