#pragma once

#include "plugins/kit/kit.h"
#include "plugins/shared/services/services.h"
#include "plugins/shared/model_scene/model_scene.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "plugins/shared/local_archive/local_archive.h"
#include "plugins/materials/tools/source/source.h"
#include "render/camera/camera.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/material_params/material_params.h"
#include "assets/vmdl/vmdl.h"

namespace materials {

	using plugin::tone;

	namespace metric = ui::metric;

	constexpr int32_t plugin_command_count = 1;

	class editor : public plugin::kit, public plugin::tool, public services::material_editing {

	public:

		const plugin::about& describe ( ) const override;

		void attach ( plugin::host& owner_host ) override;

		int32_t command_count ( ) const override;

		const plugin::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		bool script ( const wchar_t* word, const wchar_t* rest ) override;

		bool key ( uint32_t code ) override;

		bool wants_scene ( ) const override;

		void render_scene ( ) override;

		void lost_device ( ) override;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void* service ( const wchar_t* name ) override;

		bool open_material_entry ( int32_t entry ) override;

		bool open_material_bytes ( const uint8_t* data, uint64_t size, const wchar_t* path );

		services::archive_access* archive_service ( ) const;

		int32_t mcp_tool_count ( ) const override;

		const plugin::mcp_tool_info* mcp_tool ( int32_t index ) const override;

		bool mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) override;

		services::local_archive material_local_archive;

		services::archive_access* material_archive_override = nullptr;

		bool material_set_value ( int32_t row, const wchar_t* text, const wchar_t* label );

		bool material_set_item ( int32_t item, const wchar_t* text, const wchar_t* label );

		bool material_add ( int32_t kind, const wchar_t* name, const wchar_t* text, const wchar_t* label );

		bool material_undo ( );

		bool material_redo ( );

		void material_go ( int32_t at );

		void material_rebuild ( );

		bool material_save ( const wchar_t* folder );

		bool material_new ( int32_t index, const wchar_t* name );

		void draw_material_start ( math::rect area );

		void draw_material_editor ( math::rect area );

		void draw_material_params ( math::rect area );

		void draw_material_history ( math::rect area );

		void draw_material_preview ( math::rect view );

		assets::editable_doc material;

		assets::material_rows material_table;

		doc_history::history material_steps;

		base::text material_problem;

		base::text material_save_note;

		plugin::field material_save_folder;

		plugin::field params_filter;

		plugin::field param_edit;

		int32_t param_edit_item = -1;

		double param_edit_started = 0.0;

		int32_t param_pick = -1;

		plugin::scroller params_scroll;

		render::orbit_camera preview_camera;

		stage::model_scene preview_stage;

		stage::scene_frame preview_frame;

		assets::model_mesh preview_mesh;

		preview_source preview_bytes;

		base::list < float > preview_lines;

		int32_t preview_mesh_revision = 0;

		bool preview_wanted = false;

		bool preview_frame_pending = false;

		math::vec2 preview_drag_from;

		bool material_open = false;

		bool material_alone = false;

	};

	extern const plugin::about plugin_about;

	extern const plugin::command_info plugin_commands [ plugin_command_count ];

	plugin::tool* create ( uint32_t version );

}