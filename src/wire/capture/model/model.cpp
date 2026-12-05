#include "wire/capture/model/model.h"
#include "base/strings/strings.h"

const wchar_t* wire::api_name ( api call ) {

	static const wchar_t* const names [ static_cast < int32_t > ( api::COUNT ) ] = { L"send", L"recv", L"sendto", L"recvfrom", L"WSASend", L"WSARecv", L"SSL_write", L"SSL_read", L"EncryptMessage", L"DecryptMessage", L"write", L"read", L"sendmsg", L"recvmsg" };
	int32_t index = static_cast < int32_t > ( call );

	return index >= 0 && index < static_cast < int32_t > ( api::COUNT ) ? names [ index ] : L"?";

}

bool wire::api_outgoing ( api call ) {

	switch ( call ) {

		case api::SEND:
		case api::SENDTO:
		case api::WSA_SEND:
		case api::SSL_WRITE:
		case api::ENCRYPT:
		case api::WRITE:
		case api::SENDMSG:
			return true;

		default:
			return false;

	}

}

bool wire::api_plaintext ( api call ) {

	return call == api::SSL_WRITE || call == api::SSL_READ || call == api::ENCRYPT || call == api::DECRYPT;

}

int32_t wire::find_api ( const wchar_t* name ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( api::COUNT ); i++ ) {

		if ( base::compare_folded ( name, api_name ( static_cast < api > ( i ) ) ) == 0 )
			return i;

	}

	return -1;

}