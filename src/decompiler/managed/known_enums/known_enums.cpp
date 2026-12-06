#include "decompiler/managed/known_enums/known_enums.h"

namespace {

	const decompiler::managed::known_member attribute_targets [ ] = {

		{ "Assembly", 1 }, { "Module", 2 }, { "Class", 4 }, { "Struct", 8 }, { "Enum", 16 }, { "Constructor", 32 }, { "Method", 64 }, { "Property", 128 },
		{ "Field", 256 }, { "Event", 512 }, { "Interface", 1024 }, { "Parameter", 2048 }, { "Delegate", 4096 }, { "ReturnValue", 8192 }, { "GenericParameter", 16384 }, { "All", 32767 },

	};

	const decompiler::managed::known_member layout_kind [ ] = { { "Sequential", 0 }, { "Explicit", 2 }, { "Auto", 3 } };

	const decompiler::managed::known_member char_set [ ] = { { "None", 1 }, { "Ansi", 2 }, { "Unicode", 3 }, { "Auto", 4 } };

	const decompiler::managed::known_member calling_convention [ ] = { { "Winapi", 1 }, { "Cdecl", 2 }, { "StdCall", 3 }, { "ThisCall", 4 }, { "FastCall", 5 } };

	const decompiler::managed::known_member browsable_state [ ] = { { "Never", 0 }, { "Collapsed", 2 }, { "RootHidden", 3 } };

	const decompiler::managed::known_member editor_state [ ] = { { "Always", 0 }, { "Never", 1 }, { "Advanced", 2 } };

	const decompiler::managed::known_member impl_options [ ] = {

		{ "Unmanaged", 4 }, { "NoInlining", 8 }, { "ForwardRef", 16 }, { "Synchronized", 32 }, { "NoOptimization", 64 }, { "PreserveSig", 128 },
		{ "AggressiveInlining", 256 }, { "AggressiveOptimization", 512 }, { "InternalCall", 4096 },

	};

	const decompiler::managed::known_member class_interface [ ] = { { "None", 0 }, { "AutoDispatch", 1 }, { "AutoDual", 2 } };

	const decompiler::managed::known_member com_interface [ ] = { { "InterfaceIsDual", 0 }, { "InterfaceIsIUnknown", 1 }, { "InterfaceIsIDispatch", 2 }, { "InterfaceIsIInspectable", 3 } };

	const decompiler::managed::known_member security_action [ ] = {

		{ "Demand", 2 }, { "Assert", 3 }, { "Deny", 4 }, { "PermitOnly", 5 }, { "LinkDemand", 6 }, { "InheritanceDemand", 7 },
		{ "RequestMinimum", 8 }, { "RequestOptional", 9 }, { "RequestRefuse", 10 },

	};

	const decompiler::managed::known_member serialization_visibility [ ] = { { "Hidden", 0 }, { "Visible", 1 }, { "Content", 2 } };

	bool same_utf8 ( const char* left, const char* right ) {

		while ( *left && *left == *right ) {

			left++;
			right++;

		}

		return *left == *right;

	}

	bool same_span ( const uint8_t* text, uint32_t length, const char* name ) {

		uint32_t i = 0;

		for ( ; i < length && name [ i ]; i++ ) {

			if ( text [ i ] != static_cast < uint8_t > ( name [ i ] ) )
				return false;

		}

		return i == length && !name [ i ];

	}

	void put_utf8 ( base::writer& out, const char* text ) {

		for ( ; *text; text++ )
			out.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *text ) ) );

	}

}

const decompiler::managed::known_enum decompiler::managed::known_enums [ ] = {

	{ "System", "AttributeTargets", true, attribute_targets, 16 },
	{ "System.Runtime.InteropServices", "LayoutKind", false, layout_kind, 3 },
	{ "System.Runtime.InteropServices", "CharSet", false, char_set, 4 },
	{ "System.Runtime.InteropServices", "CallingConvention", false, calling_convention, 5 },
	{ "System.Diagnostics", "DebuggerBrowsableState", false, browsable_state, 3 },
	{ "System.ComponentModel", "EditorBrowsableState", false, editor_state, 3 },
	{ "System.Runtime.CompilerServices", "MethodImplOptions", true, impl_options, 9 },
	{ "System.Runtime.InteropServices", "ClassInterfaceType", false, class_interface, 3 },
	{ "System.Runtime.InteropServices", "ComInterfaceType", false, com_interface, 4 },
	{ "System.Security.Permissions", "SecurityAction", false, security_action, 9 },
	{ "System.ComponentModel", "DesignerSerializationVisibility", false, serialization_visibility, 3 },

};

const int32_t decompiler::managed::known_enum_count = sizeof ( known_enums ) / sizeof ( known_enums [ 0 ] );

const decompiler::managed::known_enum* decompiler::managed::find_known_enum ( const char* space, const char* name ) {

	if ( !space || !name )
		return nullptr;

	for ( int32_t i = 0; i < known_enum_count; i++ ) {

		if ( same_utf8 ( known_enums [ i ].space, space ) && same_utf8 ( known_enums [ i ].name, name ) )
			return &known_enums [ i ];

	}

	return nullptr;

}

const decompiler::managed::known_enum* decompiler::managed::find_known_enum_serialized ( const uint8_t* text, uint32_t length ) {

	if ( !text )
		return nullptr;

	uint32_t end = 0;

	while ( end < length && text [ end ] != ',' )
		end++;

	uint32_t dot = end;

	while ( dot > 0 && text [ dot - 1 ] != '.' )
		dot--;

	if ( !dot )
		return nullptr;

	for ( int32_t i = 0; i < known_enum_count; i++ ) {

		if ( same_span ( text, dot - 1, known_enums [ i ].space ) && same_span ( text + dot, end - dot, known_enums [ i ].name ) )
			return &known_enums [ i ];

	}

	return nullptr;

}

bool decompiler::managed::known_enum_text ( const known_enum& item, int64_t value, base::writer& out ) {

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( item.members [ i ].value == value ) {

			put_utf8 ( out, item.name );
			out.add ( L'.' );
			put_utf8 ( out, item.members [ i ].name );

			return true;

		}

	}

	if ( !item.flags || value <= 0 )
		return false;

	uint64_t covered = 0;
	int32_t parts = 0;
	base::writer joined;

	for ( int32_t i = 0; i < item.count; i++ ) {

		uint64_t bits = static_cast < uint64_t > ( item.members [ i ].value );

		if ( !bits || ( bits & ( bits - 1 ) ) || !( static_cast < uint64_t > ( value ) & bits ) || ( covered & bits ) )
			continue;

		if ( parts++ )
			joined.add ( L" | " );

		put_utf8 ( joined, item.name );
		joined.add ( L'.' );
		put_utf8 ( joined, item.members [ i ].name );
		covered |= bits;

	}

	if ( parts < 2 || covered != static_cast < uint64_t > ( value ) )
		return false;

	out.add ( joined.text ( ) );

	return true;

}