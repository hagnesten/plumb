#pragma once

#include "plugins/kit/kit.h"
#include "assets/model_doc/model_doc.h"

namespace models {

	using plugin::tone;

	namespace metric = ui::metric;

	constexpr int32_t plugin_command_count = 1;

	class editor : public plugin::kit, public plugin::tool {

	public:

		const plugin::about& describe ( ) const override;

		void attach ( plugin::host& owner_host ) override;

		int32_t command_count ( ) const override;

		const plugin::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void draw_model_editor ( math::rect area );

		assets::model_doc model;

		bool model_open = false;

		bool model_alone = false;

	};

	extern const plugin::about plugin_about;

	extern const plugin::command_info plugin_commands [ plugin_command_count ];

	plugin::tool* create ( uint32_t version );

}