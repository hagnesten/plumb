#include "decompiler/interproc/hints/hints.h"
#include "base/strings/strings.h"

bool decompiler::hint_worthy ( const wchar_t* type ) {

	if ( !type || !type [ 0 ] )
		return false;

	int32_t length = base::text_length ( type );

	if ( type [ length - 1 ] != L'*' )
		return false;

	const wchar_t* const vague [ ] = { L"_BYTE", L"_WORD", L"_DWORD", L"_QWORD", L"_OWORD", L"__int", L"void", L"char", L"unsigned", L"int ", L"int*", L"LPVOID", L"PVOID" };

	for ( const wchar_t* word : vague ) {

		int32_t k = 0;

		while ( word [ k ] && type [ k ] == word [ k ] )
			k++;

		if ( !word [ k ] )
			return false;

	}

	return true;

}

int32_t decompiler::param_key_index ( const wchar_t* key ) {

	if ( !key || key [ 0 ] != L'a' || key [ 1 ] < L'1' || key [ 1 ] > L'9' )
		return -1;

	int32_t number = 0;

	for ( const wchar_t* at = key + 1; *at; at++ ) {

		if ( *at < L'0' || *at > L'9' )
			return -1;

		number = number * 10 + ( *at - L'0' );

	}

	return number - 1;

}

const wchar_t* decompiler::hint_store::find ( uint64_t function, int32_t index ) const {

	for ( const param_hint& item : items ) {

		if ( item.function == function && item.index == index )
			return item.conflict ? nullptr : item.type;

	}

	return nullptr;

}

bool decompiler::hint_store::add ( uint64_t function, int32_t index, const wchar_t* type ) {

	for ( param_hint& item : items ) {

		if ( item.function != function || item.index != index )
			continue;

		if ( item.conflict || base::same_text ( item.type, type ) )
			return false;

		item.conflict = true;

		return true;

	}

	param_hint& made = items.emplace ( );

	made.function = function;
	made.index = index;
	base::copy_text ( type, made.type, 64 );

	return true;

}

int32_t decompiler::hint_store::absorb ( const result& code ) {

	int32_t changed = 0;

	for ( const call_hint& item : code.call_hints )
		changed += add ( item.target, item.index, item.type ) ? 1 : 0;

	return changed;

}

void decompiler::hint_store::clear ( ) {

	items.clear ( );

}
