#pragma once

#include "plugins/kit/kit.h"
#include "plugins/shared/services/services.h"
#include "assets/model_doc/model_doc.h"
#include "assets/model_outline/model_outline.h"
#include "assets/vmdl/vmdl.h"

namespace models {

	using plugin::tone;

	namespace metric = ui::metric;

	constexpr int32_t plugin_command_count = 1;

	class editor : public plugin::kit, public plugin::tool, public services::model_editing {

	public:

		const plugin::about& describe ( ) const override;

		void attach ( plugin::host& owner_host ) override;

		int32_t command_count ( ) const override;

		const plugin::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		bool script ( const wchar_t* word, const wchar_t* rest ) override;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void* service ( const wchar_t* name ) override;

		bool open_model_entry ( int32_t entry ) override;

		bool open_model_bytes ( const uint8_t* data, uint64_t size, const wchar_t* path );

		services::archive_access* archive_service ( ) const;

		void draw_model_editor ( math::rect area );

		void draw_model_outliner ( math::rect area );

		void draw_model_inspector ( math::rect area );

		bool outline_hidden ( int32_t row ) const;

		assets::model_doc model;

		base::list < assets::outline_item > model_outline;

		base::list < base::text > outline_closed;

		int32_t outline_pick = -1;

		plugin::scroller outline_scroll;

		plugin::scroller inspector_scroll;

		assets::model_mesh model_mesh;

		base::text model_problem;

		bool model_open = false;

		bool model_alone = false;

	};

	extern const plugin::about plugin_about;

	extern const plugin::command_info plugin_commands [ plugin_command_count ];

	plugin::tool* create ( uint32_t version );

}