#pragma once

#include "base/types/types.h"

namespace platform {

	constexpr int64_t no_socket = -1;

	struct ipv4_address {

		uint8_t octets [ 4 ] = { };

	};

	struct socket_address {

		uint16_t family = 2;
		uint16_t port = 0;
		uint8_t address [ 4 ] = { };
		uint8_t zero [ 8 ] = { };

	};

#if defined ( _WIN32 )

	typedef int ( __stdcall* winsock_startup ) ( unsigned short, void* );
	typedef uintptr_t ( __stdcall* winsock_socket ) ( int, int, int );
	typedef int ( __stdcall* winsock_connect ) ( uintptr_t, const void*, int );
	typedef int ( __stdcall* winsock_send ) ( uintptr_t, const char*, int, int );
	typedef int ( __stdcall* winsock_receive ) ( uintptr_t, char*, int, int );
	typedef int ( __stdcall* winsock_close ) ( uintptr_t );
	typedef int ( __stdcall* winsock_poll ) ( void*, unsigned long, int );
	typedef int ( __stdcall* winsock_control ) ( uintptr_t, long, unsigned long* );
	typedef int ( __stdcall* winsock_get_option ) ( uintptr_t, int, int, char*, int* );
	typedef int ( __stdcall* winsock_set_option ) ( uintptr_t, int, int, const char*, int );
	typedef int ( __stdcall* winsock_error ) ( );
	typedef int ( __stdcall* winsock_lookup ) ( const char*, const char*, const void*, void** );
	typedef void ( __stdcall* winsock_free_lookup ) ( void* );

	struct winsock_poll_entry {

		uintptr_t socket;
		short events;
		short returned;

	};

	struct winsock_lookup_result {

		int flags;
		int family;
		int type;
		int protocol;
		size_t length;
		char* canonical;
		socket_address* address;
		winsock_lookup_result* next;

	};

	struct winsock_table {

		bool tried = false;
		bool ready = false;
		winsock_startup startup = nullptr;
		winsock_socket open = nullptr;
		winsock_connect link = nullptr;
		winsock_send write = nullptr;
		winsock_receive read = nullptr;
		winsock_close shut = nullptr;
		winsock_poll poll = nullptr;
		winsock_control control = nullptr;
		winsock_get_option option = nullptr;
		winsock_set_option set_option = nullptr;
		winsock_error error = nullptr;
		winsock_lookup lookup = nullptr;
		winsock_free_lookup free_lookup = nullptr;

	};

	extern winsock_table winsock;

	bool load_winsock ( );

#elif defined ( __linux__ )

	struct socket_poll_entry {

		int32_t socket;
		int16_t events;
		int16_t returned;

	};

#if defined ( __x86_64__ )
	constexpr long socket_get_option = 55;
	constexpr long socket_set_option = 54;
#else
	constexpr long socket_get_option = 209;
	constexpr long socket_set_option = 208;
#endif

	long poll_socket ( int64_t socket, int16_t events, int32_t timeout_ms );

#endif

	uint16_t network_order ( uint16_t value );

	bool parse_ipv4 ( const char* text, ipv4_address& out );

	bool loopback_name ( const char* host, ipv4_address& out );

	bool resolve_host ( const char* host, ipv4_address& out );

	int64_t tcp_connect ( const char* host, uint16_t port, int32_t timeout_ms );

	bool tcp_send ( int64_t socket, const void* data, int32_t size );

	int32_t tcp_receive ( int64_t socket, void* out, int32_t room, int32_t timeout_ms );

	void tcp_close ( int64_t socket );

}
