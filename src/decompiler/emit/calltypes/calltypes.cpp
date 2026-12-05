#include "decompiler/emit/calltypes/calltypes.h"
#include "decompiler/emit/flags/flags.h"
#include "decompiler/lift/intrinsics/intrinsics.h"
#include "decompiler/emit/sink/sink.h"
#include "decompiler/literals/literals.h"
#include "decompiler/apis/apis.h"
#include "decompiler/lift/yields/yields.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"
#include "base/clock/clock.h"

bool decompiler::pointee_of ( const wchar_t* type, wchar_t* out, int32_t room ) {

	static const wchar_t* const pairs [ ] [ 2 ] = {
		{ L"LPDWORD", L"DWORD" }, { L"PDWORD", L"DWORD" }, { L"LPWORD", L"WORD" }, { L"PWORD", L"WORD" }, { L"LPLONG", L"LONG" }, { L"PLONG", L"LONG" },
		{ L"PULONG", L"ULONG" }, { L"PUINT", L"UINT" }, { L"LPBOOL", L"BOOL" }, { L"PBOOL", L"BOOL" }, { L"PSIZE_T", L"SIZE_T" }, { L"PULONG_PTR", L"ULONG_PTR" },
		{ L"PDWORD_PTR", L"DWORD_PTR" }, { L"PDWORD64", L"DWORD64" }, { L"LPHANDLE", L"HANDLE" }, { L"PHANDLE", L"HANDLE" }, { L"PHKEY", L"HKEY" },
		{ L"PLARGE_INTEGER", L"LARGE_INTEGER" }, { L"PULARGE_INTEGER", L"ULARGE_INTEGER" }, { L"LPFILETIME", L"FILETIME" }, { L"PFILETIME", L"FILETIME" },
		{ L"PLUID", L"LUID" }, { L"PREGHANDLE", L"REGHANDLE" },
	};

	for ( const auto& pair : pairs ) {

		if ( base::same_text ( pair [ 0 ], type ) ) {

			int32_t k = 0;

			for ( ; pair [ 1 ] [ k ] && k < room - 1; k++ )
				out [ k ] = pair [ 1 ] [ k ];

			out [ k ] = 0;

			return true;

		}

	}

	int32_t length = 0;

	while ( type [ length ] )
		length++;

	while ( length && type [ length - 1 ] == L' ' )
		length--;

	if ( !length || type [ length - 1 ] != L'*' )
		return false;

	length--;

	while ( length && type [ length - 1 ] == L' ' )
		length--;

	if ( !length || ( type [ length - 1 ] == L'*' && !double_pointees ) || length >= room )
		return false;

	int32_t start = 0;
	bool inner_pointer = false;

	for ( int32_t i = 0; i < length && kept_pointee_const; i++ )
		inner_pointer = inner_pointer || type [ i ] == L'*';

	if ( !inner_pointer && length > 6 && type [ 0 ] == L'c' && type [ 1 ] == L'o' && type [ 2 ] == L'n' && type [ 3 ] == L's' && type [ 4 ] == L't' && type [ 5 ] == L' ' )
		start = 6;

	int32_t k = 0;

	for ( int32_t i = start; i < length; i++ )
		out [ k++ ] = type [ i ];

	out [ k ] = 0;

	return k > 0 && !base::same_text ( out, L"void" ) && !base::same_text ( out, L"void *" ) && !base::same_text ( out, L"void*" );

}

bool decompiler::named_pointer ( const wchar_t* type ) {

	static const wchar_t* const named [ ] = { L"FILE *" };

	for ( const wchar_t* item : named ) {

		if ( base::same_text ( item, type ) )
			return true;

	}

	return false;

}

bool decompiler::named_param ( const wchar_t* type ) {

	static const wchar_t* const named [ ] = { L"FILE *", L"const WCHAR *", L"WCHAR *", L"LPCWSTR", L"LPWSTR" };

	for ( const wchar_t* item : named ) {

		if ( base::same_text ( item, type ) )
			return true;

	}

	return false;

}

void decompiler::infer_call_types ( builder& b, base::list < base::text >& out ) {

	out.clear ( );
	out.resize ( b.vars.size ( ) );

	if ( !b.names )
		return;

	uint64_t cached_target = 0;
	bool cached_ok = false;
	bool cached_derived = false;
	c_prototype* shape = new c_prototype ( );
	base::list < uint8_t > held;

	held.fill ( b.vars.size ( ), 0 );

	auto load = [ & ] ( uint64_t target ) {

		if ( target == cached_target )
			return cached_ok;

		cached_target = target;
		cached_ok = false;
		cached_derived = false;

		const wchar_t* declared = target ? b.names->prototype ( target ) : nullptr;
		base::writer problem;
		wchar_t callee [ 200 ];

		if ( !declared && api_types && target && b.names->name ( target, true, callee, 200 ) )
			declared = api_prototype ( callee );

		if ( !declared && derived_types && target ) {

			declared = b.names->derived ( target );
			cached_derived = declared != nullptr;

		}

		if ( declared && parse_prototype ( declared, b.long_mode, *shape, problem ) )
			cached_ok = true;

		return cached_ok;

	};

	auto offer = [ & ] ( int32_t v, const wchar_t* type, bool slot = false ) {

		if ( v < 0 || v >= b.vars.count ( ) || !type || !type [ 0 ] || !out [ static_cast < size_t > ( v ) ].empty ( ) )
			return;

		c_type parsed;
		wchar_t clean [ 64 ];

		if ( !parse_type ( type, b.long_mode, parsed, clean, 64 ) || parsed.empty || !parsed.size )
			return;

		bool smaller_slot = slot && ida_typedefs && b.vars [ static_cast < size_t > ( v ) ].kind == var_kind::STACK && parsed.size < b.vars [ static_cast < size_t > ( v ) ].size && parsed.size >= 4;

		if ( parsed.size != b.vars [ static_cast < size_t > ( v ) ].size && !smaller_slot )
			return;

		out [ static_cast < size_t > ( v ) ].set ( clean );

	};

	for ( const statement& item : b.statements ) {

		if ( item.kind != stmt::ASSIGN || item.left < 0 || item.right < 0 )
			continue;

		const expr& left = b.exprs [ static_cast < size_t > ( item.left ) ];
		const expr& right = b.exprs [ static_cast < size_t > ( item.right ) ];

		if ( left.kind != op::VAR || right.kind != op::CALL || !load ( static_cast < uint64_t > ( right.value ) ) )
			continue;

		if ( cached_derived && !( derived_named_results && shape->result_type.pointer && named_pointer ( shape->result ) ) )
			continue;

		if ( !shape->result_type.empty )
			offer ( static_cast < int32_t > ( left.value ), shape->result );

	}

	for ( const expr& item : b.exprs ) {

		if ( item.kind != op::CALL || !item.value || !load ( static_cast < uint64_t > ( item.value ) ) )
			continue;

		for ( int32_t i = 0; i < item.arg_count && i < shape->count; i++ ) {

			int32_t index = b.args [ static_cast < size_t > ( item.first_arg + i ) ];

			while ( api_types && index >= 0 && b.exprs [ static_cast < size_t > ( index ) ].kind == op::CAST && b.exprs [ static_cast < size_t > ( index ) ].a >= 0 && b.exprs [ static_cast < size_t > ( b.exprs [ static_cast < size_t > ( index ) ].a ) ].kind == op::ADDRESS )
				index = b.exprs [ static_cast < size_t > ( index ) ].a;

			if ( index < 0 )
				continue;

			const expr& passed = b.exprs [ static_cast < size_t > ( index ) ];

			bool named_local = derived_named_locals && passed.kind == op::VAR && b.vars [ static_cast < size_t > ( passed.value ) ].kind == var_kind::REGISTER && named_param ( shape->types [ i ] );
			bool loaded_void = loaded_params && ( ( passed.kind == op::LOAD && base::same_text ( shape->types [ i ], L"const void *" ) ) || ( passed.kind == op::ADDRESS && passed.a < 0 && base::same_text ( shape->types [ i ], L"const void **" ) ) );

			if ( cached_derived && !named_local && !loaded_void && ( passed.kind != op::VAR || b.vars [ static_cast < size_t > ( passed.value ) ].kind != var_kind::PARAMETER || !( base::same_text ( shape->types [ i ], L"unsigned __int64" ) || base::same_text ( shape->types [ i ], L"unsigned int" ) || base::same_text ( shape->types [ i ], L"unsigned __int16" ) || base::same_text ( shape->types [ i ], L"unsigned __int8" ) || ( derived_named_params && named_param ( shape->types [ i ] ) ) ) ) )
				continue;

			if ( passed.kind == op::VAR ) {

				bool constants_only = b.vars [ static_cast < size_t > ( passed.value ) ].kind != var_kind::PARAMETER;
				bool written = false;

				for ( const statement& line : b.statements ) {

					if ( line.kind != stmt::ASSIGN || line.left < 0 || line.right < 0 || b.exprs [ static_cast < size_t > ( line.left ) ].kind != op::VAR || b.exprs [ static_cast < size_t > ( line.left ) ].value != passed.value )
						continue;

					written = true;

					if ( b.exprs [ static_cast < size_t > ( line.right ) ].kind != op::CONST )
						constants_only = false;

				}

				if ( !( constants_only && written ) )
					offer ( static_cast < int32_t > ( passed.value ), shape->types [ i ] );

			}
			else if ( passed.kind == op::ADDRESS && ( passed.a < 0 || ( api_types && b.exprs [ static_cast < size_t > ( passed.a ) ].kind == op::VAR ) ) ) {

				wchar_t inner [ 64 ];
				int64_t target_var = passed.a < 0 ? passed.value : b.exprs [ static_cast < size_t > ( passed.a ) ].value;

				if ( pointee_of ( shape->types [ i ], inner, 64 ) ) {

					bool fresh = target_var >= 0 && target_var < out.count ( ) && out [ static_cast < size_t > ( target_var ) ].empty ( );

					offer ( static_cast < int32_t > ( target_var ), inner, true );

					for ( int32_t k = 0; fresh && kept_pointee_const && inner [ k ]; k++ ) {

						if ( inner [ k ] == L'*' ) {

							held [ static_cast < size_t > ( target_var ) ] = 1;

							break;

						}

					}

				}

			}
			else if ( loaded_params && passed.kind == op::LOAD && passed.size == 8 && passed.a >= 0 && b.exprs [ static_cast < size_t > ( passed.a ) ].kind == op::VAR && b.vars [ static_cast < size_t > ( b.exprs [ static_cast < size_t > ( passed.a ) ].value ) ].kind == var_kind::PARAMETER && b.long_mode ) {

				static const wchar_t* const underlying [ ] [ 2 ] = { { L"LPCVOID", L"const void **" }, { L"LPVOID", L"void **" }, { L"PVOID", L"void **" }, { L"LPCWSTR", L"const WCHAR **" }, { L"LPWSTR", L"WCHAR **" }, { L"LPCSTR", L"const CHAR **" }, { L"LPSTR", L"CHAR **" }, { L"const void *", L"const void **" } };

				for ( const auto& pair : underlying ) {

					if ( base::same_text ( shape->types [ i ], pair [ 0 ] ) )
						offer ( static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( passed.a ) ].value ), pair [ 1 ] );

				}

			}

		}

	}

	delete shape;

	if ( intrinsic_types ) {

		for ( const expr& item : b.exprs ) {

			if ( item.kind != op::INTRINSIC || item.arg_count != 3 )
				continue;

			const wchar_t* called = intrinsic_name ( static_cast < int32_t > ( item.value ) );
			bool fill = base::same_text ( called, L"memset" );

			if ( !fill && !base::same_text ( called, L"qmemcpy" ) )
				continue;

			const wchar_t* types [ 3 ] = { L"void *", fill ? L"char" : L"const void *", L"unsigned __int64" };

			for ( int32_t i = 0; i < 3; i++ ) {

				int32_t index = b.args [ static_cast < size_t > ( item.first_arg + i ) ];

				while ( index >= 0 && b.exprs [ static_cast < size_t > ( index ) ].kind == op::CAST )
					index = b.exprs [ static_cast < size_t > ( index ) ].a;

				if ( index < 0 || b.exprs [ static_cast < size_t > ( index ) ].kind != op::VAR )
					continue;

				int32_t v = static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( index ) ].value );

				if ( v < 0 || v >= b.vars.count ( ) || b.vars [ static_cast < size_t > ( v ) ].kind != var_kind::PARAMETER || !out [ static_cast < size_t > ( v ) ].empty ( ) )
					continue;

				if ( i == 1 && fill && b.vars [ static_cast < size_t > ( v ) ].size >= 1 ) {

					out [ static_cast < size_t > ( v ) ].set ( L"char" );

					continue;

				}

				offer ( v, types [ i ] );

			}

		}

	}

	for ( const statement& item : b.statements ) {

		if ( !teb_types || item.kind != stmt::ASSIGN || item.left < 0 || item.right < 0 || b.exprs [ static_cast < size_t > ( item.left ) ].kind != op::VAR )
			continue;

		const expr& right = b.exprs [ static_cast < size_t > ( item.right ) ];

		if ( right.kind == op::INTRINSIC && right.size == 8 && base::starts_with ( intrinsic_name ( static_cast < int32_t > ( right.value ) ), base::text_length ( intrinsic_name ( static_cast < int32_t > ( right.value ) ) ), L"_Interlocked" ) ) {

			offer ( static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( item.left ) ].value ), L"signed __int64" );

			continue;

		}

		if ( right.kind != op::LOAD || right.a < 0 || right.size != 8 )
			continue;

		const expr& where = b.exprs [ static_cast < size_t > ( right.a ) ];
		int32_t root = where.kind == op::ADD ? where.a : right.a;
		int64_t field = where.kind == op::ADD && where.b >= 0 && b.exprs [ static_cast < size_t > ( where.b ) ].kind == op::CONST ? b.exprs [ static_cast < size_t > ( where.b ) ].value : 0;

		if ( root < 0 || b.exprs [ static_cast < size_t > ( root ) ].kind != op::INTRINSIC || b.exprs [ static_cast < size_t > ( root ) ].arg_count != 0 || !base::same_text ( intrinsic_name ( static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( root ) ].value ) ), L"NtCurrentTeb" ) )
			continue;

		if ( field >= 8 && field <= 40 && field % 8 == 0 )
			offer ( static_cast < int32_t > ( b.exprs [ static_cast < size_t > ( item.left ) ].value ), L"PVOID" );

	}

	for ( int32_t round = 0; round < 4; round++ ) {

		bool moved = false;

		for ( const statement& item : b.statements ) {

			if ( item.kind != stmt::ASSIGN || item.left < 0 || item.right < 0 )
				continue;

			const expr& left = b.exprs [ static_cast < size_t > ( item.left ) ];
			const expr& right = b.exprs [ static_cast < size_t > ( item.right ) ];
			bool narrow_copy = right.kind == op::VAR && right.size == 4 && left.size == 8;

			if ( widened_param_types && left.kind == op::VAR && narrow_copy ) {

				int32_t into = static_cast < int32_t > ( left.value );
				int32_t from = static_cast < int32_t > ( right.value );

				if ( into >= 0 && from >= 0 && into < out.count ( ) && from < out.count ( ) && out [ static_cast < size_t > ( from ) ].empty ( ) && !out [ static_cast < size_t > ( into ) ].empty ( ) && b.vars [ static_cast < size_t > ( from ) ].kind == var_kind::PARAMETER && b.vars [ static_cast < size_t > ( from ) ].position >= 0 && b.vars [ static_cast < size_t > ( from ) ].position < 4 && b.vars [ static_cast < size_t > ( into ) ].size == 8 ) {

					out [ static_cast < size_t > ( from ) ].set ( out [ static_cast < size_t > ( into ) ].get ( ) );
					moved = true;

				}

				continue;

			}

			if ( left.kind != op::VAR || right.kind != op::VAR )
				continue;

			int32_t into = static_cast < int32_t > ( left.value );
			int32_t from = static_cast < int32_t > ( right.value );

			if ( into < 0 || from < 0 || into >= out.count ( ) || from >= out.count ( ) || held [ static_cast < size_t > ( into ) ] || held [ static_cast < size_t > ( from ) ] )
				continue;

			if ( out [ static_cast < size_t > ( into ) ].empty ( ) && !out [ static_cast < size_t > ( from ) ].empty ( ) && b.vars [ static_cast < size_t > ( into ) ].size == b.vars [ static_cast < size_t > ( from ) ].size ) {

				out [ static_cast < size_t > ( into ) ].set ( out [ static_cast < size_t > ( from ) ].get ( ) );
				moved = true;

			} else if ( out [ static_cast < size_t > ( from ) ].empty ( ) && !out [ static_cast < size_t > ( into ) ].empty ( ) && b.vars [ static_cast < size_t > ( into ) ].size == b.vars [ static_cast < size_t > ( from ) ].size ) {

				out [ static_cast < size_t > ( from ) ].set ( out [ static_cast < size_t > ( into ) ].get ( ) );
				moved = true;

			}

		}

		if ( !moved )
			break;

	}

	if ( forwarded_params )
		forward_param_types ( b, out );

}

void decompiler::forward_param_types ( builder& b, base::list < base::text >& out ) {

	if ( !b.names )
		return;

	int32_t total = b.vars.count ( );
	base::list < int32_t > uses;
	base::list < int32_t > passed;
	base::list < base::text > wanted;
	base::list < uint8_t > clash;

	uses.fill ( static_cast < size_t > ( total ), 0 );
	passed.fill ( static_cast < size_t > ( total ), 0 );
	wanted.resize ( static_cast < size_t > ( total ) );
	clash.fill ( static_cast < size_t > ( total ), 0 );

	c_prototype shape;

	auto visit = [ & ] ( auto& self, int32_t e, int32_t depth ) -> void {

		if ( e < 0 || depth > 64 )
			return;

		const expr& node = b.exprs [ static_cast < size_t > ( e ) ];

		if ( node.kind == op::VAR && node.value >= 0 && node.value < total )
			uses [ static_cast < size_t > ( node.value ) ]++;

		if ( node.kind == op::CALL && node.value && !b.names->prototype ( static_cast < uint64_t > ( node.value ) ) ) {

			const wchar_t* text = b.names->derived ( static_cast < uint64_t > ( node.value ) );
			base::writer problem;

			if ( text && parse_prototype ( text, b.long_mode, shape, problem ) ) {

				for ( int32_t i = 0; i < node.arg_count && i < shape.count; i++ ) {

					const expr& arg = b.exprs [ static_cast < size_t > ( b.args [ static_cast < size_t > ( node.first_arg + i ) ] ) ];

					if ( arg.kind != op::VAR || arg.value < 0 || arg.value >= total || !shape.types [ i ] [ 0 ] )
						continue;

					size_t v = static_cast < size_t > ( arg.value );

					passed [ v ]++;

					if ( wanted [ v ].empty ( ) )
						wanted [ v ].set ( shape.types [ i ] );
					else if ( !base::same_text ( wanted [ v ].get ( ), shape.types [ i ] ) )
						clash [ v ] = 1;

				}

			}

		}

		self ( self, node.a, depth + 1 );
		self ( self, node.b, depth + 1 );
		self ( self, node.c, depth + 1 );

		for ( int32_t i = 0; i < node.arg_count; i++ )
			self ( self, b.args [ static_cast < size_t > ( node.first_arg + i ) ], depth + 1 );

	};

	for ( const statement& line : b.statements ) {

		if ( line.kind == stmt::NOP || line.kind == stmt::ASM )
			continue;

		visit ( visit, line.left, 0 );
		visit ( visit, line.right, 0 );

	}

	for ( const block_code& block : b.code ) {

		if ( !block.reachable )
			continue;

		visit ( visit, block.condition, 0 );
		visit ( visit, block.selector, 0 );
		visit ( visit, block.returned, 0 );

	}

	for ( int32_t v = 0; v < total && v < out.count ( ); v++ ) {

		const variable& item = b.vars [ static_cast < size_t > ( v ) ];

		if ( item.kind != var_kind::PARAMETER || ( item.bits & FLOATING ) || !out [ static_cast < size_t > ( v ) ].empty ( ) || clash [ static_cast < size_t > ( v ) ] || !passed [ static_cast < size_t > ( v ) ] || passed [ static_cast < size_t > ( v ) ] != uses [ static_cast < size_t > ( v ) ] )
			continue;

		c_type parsed;
		wchar_t clean [ 64 ];

		const wchar_t* text = wanted [ static_cast < size_t > ( v ) ].get ( );

		if ( text [ 0 ] == L'_' && ( text [ 1 ] == L'B' || text [ 1 ] == L'W' || text [ 1 ] == L'D' || text [ 1 ] == L'Q' ) )
			continue;

		if ( !parse_type ( text, b.long_mode, parsed, clean, 64 ) || parsed.empty || !parsed.size || parsed.size > item.size )
			continue;

		out [ static_cast < size_t > ( v ) ].set ( clean );

	}

}

const wchar_t* decompiler::returned_pointer ( const builder& b ) {

	const wchar_t* found = nullptr;

	for ( const block_code& item : b.code ) {

		if ( !item.reachable || item.end != term::RETURN )
			continue;

		if ( item.returned < 0 )
			return nullptr;

		const expr& back = b.exprs [ static_cast < size_t > ( item.returned ) ];

		if ( call_elements && back.kind == op::ADD && back.a >= 0 && back.b >= 0 && b.names ) {

			const wchar_t* typed = nullptr;

			for ( int32_t side = 0; side < 2 && !typed; side++ ) {

				const expr& call = b.exprs [ static_cast < size_t > ( side ? back.b : back.a ) ];
				wchar_t callee [ 200 ];

				if ( call.kind != op::CALL || !call.value || !b.names->name ( static_cast < uint64_t > ( call.value ), true, callee, 200 ) )
					continue;

				const wchar_t* api = api_prototype ( callee );
				c_prototype shape;
				base::writer problem;
				wchar_t inner [ 64 ];

				if ( api && parse_prototype ( api, b.long_mode, shape, problem ) && shape.result_type.pointer && shape.result_type.stars == 1 && pointee_of ( shape.result, inner, 64 ) && base::same_text ( inner, L"FILE" ) )
					typed = L"FILE *";

			}

			if ( !typed || ( found && !base::same_text ( found, typed ) ) )
				return nullptr;

			found = typed;

			continue;

		}

		if ( back.kind != op::VAR || back.value < 0 || back.value >= b.var_types.count ( ) || b.var_types [ static_cast < size_t > ( back.value ) ].empty ( ) )
			return nullptr;

		const wchar_t* text = b.var_types [ static_cast < size_t > ( back.value ) ].get ( );
		bool star = false;

		for ( const wchar_t* p = text; *p; p++ )
			star = star || *p == L'*';

		if ( !star || ( found && !base::same_text ( found, text ) ) )
			return nullptr;

		found = text;

	}

	return found;

}

bool decompiler::unsigned_result ( const builder& b ) {

	int32_t seen = 0;

	for ( const block_code& item : b.code ) {

		if ( !item.reachable || item.end != term::RETURN || item.returned < 0 )
			continue;

		const expr& back = b.exprs [ static_cast < size_t > ( item.returned ) ];
		bool wide_constant = back.kind == op::CONST && back.size == 8 && back.value < 0 && back.value < -0x100000000ll;
		bool marked = back.kind != op::CONST && ( back.bits & UNSIGNED ) && !( back.bits & SIGNED ) && back.size == 8;

		if ( back.kind == op::VAR && back.value >= 0 && back.value < b.vars.count ( ) )
			marked = ( b.vars [ static_cast < size_t > ( back.value ) ].bits & UNSIGNED ) && b.vars [ static_cast < size_t > ( back.value ) ].size == 8;

		if ( back.kind == op::CONST && !wide_constant && back.value >= 0 && back.value < 0x100000000ll )
			continue;

		if ( !marked && !wide_constant )
			return false;

		seen++;

	}

	return seen > 0;

}