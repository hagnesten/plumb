#pragma once

#include "plugins/particles/core/core.h"
#include "base/writer/writer.h"
#include "ui/style/icons/icons.h"
#include "assets/particle_schema/particle_schema.h"

namespace particles {

	constexpr float editor_row_indent = 14.0f;

	const wchar_t* editor_short_class ( const wchar_t* name );

	const wchar_t* editor_field_name ( const wchar_t* key );

	void editor_system_label ( const wchar_t* path, const wchar_t* root, base::writer& out );

	constexpr int32_t editor_section_count = 5;

	constexpr const wchar_t* editor_section_keys [ editor_section_count ] = { L"m_PreEmissionOperators", L"m_Emitters", L"m_Initializers", L"m_Operators", L"m_Renderers" };

	constexpr const wchar_t* editor_section_titles [ editor_section_count ] = { L"Pre-emission", L"Emitters", L"Initializers", L"Operators", L"Renderers" };

	constexpr uint32_t editor_section_icons [ editor_section_count ] = { icons::STOPWATCH, icons::BOLT, icons::ADD, icons::PROCESS, icons::VIEW };

	uint32_t editor_category_icon ( assets::schema_category category );

	bool editor_simulated ( const wchar_t* name, const wchar_t* section );

	const wchar_t* editor_leaf ( const wchar_t* path );

}