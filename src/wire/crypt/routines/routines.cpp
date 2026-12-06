#include "wire/crypt/routines/routines.h"
#include "base/strings/strings.h"

const wchar_t* wire::hint_name ( routine_hint hint ) {

	switch ( hint ) {

	case routine_hint::CHACHA:
		return L"ChaCha20 constants";

	case routine_hint::AES_TABLE:
		return L"AES S-box";

	case routine_hint::AES_INVERSE_TABLE:
		return L"AES inverse S-box";

	case routine_hint::SHA256:
		return L"SHA-256 constants";

	case routine_hint::SHA1:
		return L"SHA-1 constants";

	case routine_hint::MD5:
		return L"MD5 constants";

	case routine_hint::RC4_LOOP:
		return L"two 256-step loops, like an RC4 key schedule";

	case routine_hint::CNG_CALL:
		return L"calls the system crypto API";

	case routine_hint::TLS_CALL:
		return L"calls a TLS library";

	}

	return L"";

}

bool wire::bytes_match ( const uint8_t* data, int32_t size, int32_t at, const uint8_t* pattern, int32_t length ) {

	if ( at < 0 || at + length > size )
		return false;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( data [ at + i ] != pattern [ i ] )
			return false;

	}

	return true;

}

int32_t wire::find_crypto_constants ( const uint8_t* data, int32_t size, base::list < crypto_hit >& hits ) {

	uint8_t sigma_first [ 4 ] = { 0x65, 0x78, 0x70, 0x61 };
	uint8_t sigma_second [ 4 ] = { 0x6E, 0x64, 0x20, 0x33 };
	uint8_t sbox [ 8 ] = { 0x63, 0x7C, 0x77, 0x7B, 0xF2, 0x6B, 0x6F, 0xC5 };
	uint8_t inverse [ 8 ] = { 0x52, 0x09, 0x6A, 0xD5, 0x30, 0x36, 0xA5, 0x38 };
	uint8_t sha256 [ 8 ] = { 0x98, 0x2F, 0x8A, 0x42, 0x91, 0x44, 0x37, 0x71 };
	uint8_t sha1 [ 4 ] = { 0x99, 0x79, 0x82, 0x5A };
	uint8_t md5 [ 4 ] = { 0x78, 0xA4, 0x6A, 0xD7 };
	uint8_t compare_accumulator [ 5 ] = { 0x3D, 0x00, 0x01, 0x00, 0x00 };
	uint8_t compare_wide [ 6 ] = { 0x48, 0x3D, 0x00, 0x01, 0x00, 0x00 };

	hits.clear ( );

	for ( int32_t i = 0; i < size; i++ ) {

		if ( data [ i ] == 0x65 && bytes_match ( data, size, i, sigma_first, 4 ) ) {

			for ( int32_t k = 4; k <= 32; k++ ) {

				if ( bytes_match ( data, size, i + k, sigma_second, 4 ) ) {

					crypto_hit& made = hits.emplace ( );

					made.offset = static_cast < uint64_t > ( i );
					made.hint = routine_hint::CHACHA;

					break;

				}

			}

		} else if ( data [ i ] == 0x63 && bytes_match ( data, size, i, sbox, 8 ) ) {

			crypto_hit& made = hits.emplace ( );

			made.offset = static_cast < uint64_t > ( i );
			made.hint = routine_hint::AES_TABLE;

		} else if ( data [ i ] == 0x52 && bytes_match ( data, size, i, inverse, 8 ) ) {

			crypto_hit& made = hits.emplace ( );

			made.offset = static_cast < uint64_t > ( i );
			made.hint = routine_hint::AES_INVERSE_TABLE;

		} else if ( data [ i ] == 0x98 && bytes_match ( data, size, i, sha256, 8 ) ) {

			crypto_hit& made = hits.emplace ( );

			made.offset = static_cast < uint64_t > ( i );
			made.hint = routine_hint::SHA256;

		} else if ( data [ i ] == 0x99 && bytes_match ( data, size, i, sha1, 4 ) ) {

			crypto_hit& made = hits.emplace ( );

			made.offset = static_cast < uint64_t > ( i );
			made.hint = routine_hint::SHA1;

		} else if ( data [ i ] == 0x78 && bytes_match ( data, size, i, md5, 4 ) ) {

			crypto_hit& made = hits.emplace ( );

			made.offset = static_cast < uint64_t > ( i );
			made.hint = routine_hint::MD5;

		} else if ( ( data [ i ] == 0x3D && bytes_match ( data, size, i, compare_accumulator, 5 ) ) || ( data [ i ] == 0x48 && bytes_match ( data, size, i, compare_wide, 6 ) ) ) {

			crypto_hit& made = hits.emplace ( );

			made.offset = static_cast < uint64_t > ( i );
			made.hint = routine_hint::RC4_LOOP;

		}

	}

	return hits.count ( );

}

bool wire::crypto_import_name ( const wchar_t* name, routine_hint& hint ) {

	if ( base::starts_with ( name, base::text_length ( name ), L"BCryptEncrypt" ) || base::starts_with ( name, base::text_length ( name ), L"BCryptDecrypt" ) || base::starts_with ( name, base::text_length ( name ), L"BCryptGenerateSymmetricKey" ) || base::starts_with ( name, base::text_length ( name ), L"BCryptImportKey" ) || base::starts_with ( name, base::text_length ( name ), L"BCryptSetProperty" ) || base::starts_with ( name, base::text_length ( name ), L"CryptEncrypt" ) || base::starts_with ( name, base::text_length ( name ), L"CryptDecrypt" ) ) {

		hint = routine_hint::CNG_CALL;

		return true;

	}

	if ( base::starts_with ( name, base::text_length ( name ), L"EncryptMessage" ) || base::starts_with ( name, base::text_length ( name ), L"DecryptMessage" ) || base::starts_with ( name, base::text_length ( name ), L"SSL_write" ) || base::starts_with ( name, base::text_length ( name ), L"SSL_read" ) || base::starts_with ( name, base::text_length ( name ), L"EVP_Encrypt" ) || base::starts_with ( name, base::text_length ( name ), L"EVP_Decrypt" ) || base::starts_with ( name, base::text_length ( name ), L"EVP_Cipher" ) ) {

		hint = routine_hint::TLS_CALL;

		return true;

	}

	return false;

}