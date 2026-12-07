#pragma once

#include "ui/core/app/app.h"
#include "base/writer/writer.h"

namespace ui {

	constexpr float editor_row_indent = 14.0f;

	const wchar_t* editor_short_class ( const wchar_t* name );

	const wchar_t* editor_field_name ( const wchar_t* key );

	void editor_system_label ( const wchar_t* path, const wchar_t* root, base::writer& out );

	constexpr int32_t editor_section_count = 5;

	constexpr const wchar_t* editor_section_keys [ editor_section_count ] = { L"m_PreEmissionOperators", L"m_Emitters", L"m_Initializers", L"m_Operators", L"m_Renderers" };

	constexpr const wchar_t* editor_section_titles [ editor_section_count ] = { L"Pre-emission", L"Emitters", L"Initializers", L"Operators", L"Renderers" };

	const wchar_t* editor_leaf ( const wchar_t* path );

}