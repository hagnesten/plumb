#include "platform/network/network.h"

uint16_t platform::network_order ( uint16_t value ) {

	return static_cast < uint16_t > ( ( value >> 8 ) | ( value << 8 ) );

}

bool platform::parse_ipv4 ( const char* text, ipv4_address& out ) {

	if ( !text )
		return false;

	int32_t part = 0;
	uint32_t value = 0;
	int32_t digits = 0;

	for ( const char* at = text; ; at++ ) {

		if ( *at >= '0' && *at <= '9' ) {

			value = value * 10 + static_cast < uint32_t > ( *at - '0' );
			digits++;

			if ( value > 255 || digits > 3 )
				return false;

			continue;

		}

		if ( !digits || part > 3 )
			return false;

		out.octets [ part++ ] = static_cast < uint8_t > ( value );
		value = 0;
		digits = 0;

		if ( !*at )
			break;

		if ( *at != '.' )
			return false;

	}

	return part == 4;

}

bool platform::loopback_name ( const char* host, ipv4_address& out ) {

	const char* name = "localhost";
	int32_t i = 0;

	for ( ; name [ i ]; i++ ) {

		if ( host [ i ] != name [ i ] )
			return false;

	}

	if ( host [ i ] )
		return false;

	out.octets [ 0 ] = 127;
	out.octets [ 1 ] = 0;
	out.octets [ 2 ] = 0;
	out.octets [ 3 ] = 1;

	return true;

}

#if defined ( _WIN32 )

#include <windows.h>

platform::winsock_table platform::winsock;

bool platform::load_winsock ( ) {

	if ( winsock.tried )
		return winsock.ready;

	winsock.tried = true;

	HMODULE library = LoadLibraryW ( L"ws2_32.dll" );

	if ( !library )
		return false;

	winsock.startup = reinterpret_cast < winsock_startup > ( GetProcAddress ( library, "WSAStartup" ) );
	winsock.open = reinterpret_cast < winsock_socket > ( GetProcAddress ( library, "socket" ) );
	winsock.link = reinterpret_cast < winsock_connect > ( GetProcAddress ( library, "connect" ) );
	winsock.write = reinterpret_cast < winsock_send > ( GetProcAddress ( library, "send" ) );
	winsock.read = reinterpret_cast < winsock_receive > ( GetProcAddress ( library, "recv" ) );
	winsock.shut = reinterpret_cast < winsock_close > ( GetProcAddress ( library, "closesocket" ) );
	winsock.poll = reinterpret_cast < winsock_poll > ( GetProcAddress ( library, "WSAPoll" ) );
	winsock.control = reinterpret_cast < winsock_control > ( GetProcAddress ( library, "ioctlsocket" ) );
	winsock.option = reinterpret_cast < winsock_get_option > ( GetProcAddress ( library, "getsockopt" ) );
	winsock.set_option = reinterpret_cast < winsock_set_option > ( GetProcAddress ( library, "setsockopt" ) );
	winsock.error = reinterpret_cast < winsock_error > ( GetProcAddress ( library, "WSAGetLastError" ) );
	winsock.lookup = reinterpret_cast < winsock_lookup > ( GetProcAddress ( library, "getaddrinfo" ) );
	winsock.free_lookup = reinterpret_cast < winsock_free_lookup > ( GetProcAddress ( library, "freeaddrinfo" ) );

	if ( !winsock.startup || !winsock.open || !winsock.link || !winsock.write || !winsock.read || !winsock.shut || !winsock.poll || !winsock.control || !winsock.option || !winsock.error )
		return false;

	uint8_t data [ 512 ] = { };

	if ( winsock.startup ( 0x0202, data ) != 0 )
		return false;

	winsock.ready = true;

	return true;

}

bool platform::resolve_host ( const char* host, ipv4_address& out ) {

	if ( parse_ipv4 ( host, out ) || loopback_name ( host, out ) )
		return true;

	if ( !load_winsock ( ) || !winsock.lookup || !winsock.free_lookup )
		return false;

	winsock_lookup_result hints = { };
	winsock_lookup_result* found = nullptr;

	hints.family = 2;
	hints.type = 1;

	if ( winsock.lookup ( host, nullptr, &hints, reinterpret_cast < void** > ( &found ) ) != 0 || !found )
		return false;

	bool ok = false;

	for ( winsock_lookup_result* item = found; item && !ok; item = item->next ) {

		if ( item->family != 2 || !item->address )
			continue;

		for ( int32_t i = 0; i < 4; i++ )
			out.octets [ i ] = item->address->address [ i ];

		ok = true;

	}

	winsock.free_lookup ( found );

	return ok;

}

int64_t platform::tcp_connect ( const char* host, uint16_t port, int32_t timeout_ms ) {

	ipv4_address target;

	if ( !load_winsock ( ) || !resolve_host ( host, target ) )
		return no_socket;

	uintptr_t handle = winsock.open ( 2, 1, 6 );

	if ( handle == static_cast < uintptr_t > ( ~0ull ) )
		return no_socket;

	unsigned long blocking = 1;

	winsock.control ( handle, static_cast < long > ( 0x8004667Eu ), &blocking );

	socket_address address;

	address.port = network_order ( port );

	for ( int32_t i = 0; i < 4; i++ )
		address.address [ i ] = target.octets [ i ];

	if ( winsock.link ( handle, &address, sizeof ( address ) ) != 0 && winsock.error ( ) != 10035 ) {

		winsock.shut ( handle );

		return no_socket;

	}

	winsock_poll_entry wait = { handle, 0x10, 0 };

	if ( winsock.poll ( &wait, 1, timeout_ms ) <= 0 ) {

		winsock.shut ( handle );

		return no_socket;

	}

	int problem = 0;
	int size = sizeof ( problem );

	winsock.option ( handle, 0xFFFF, 0x1007, reinterpret_cast < char* > ( &problem ), &size );

	if ( problem ) {

		winsock.shut ( handle );

		return no_socket;

	}

	blocking = 0;
	winsock.control ( handle, static_cast < long > ( 0x8004667Eu ), &blocking );

	if ( winsock.set_option ) {

		int on = 1;

		winsock.set_option ( handle, 6, 1, reinterpret_cast < const char* > ( &on ), sizeof ( on ) );

	}

	return static_cast < int64_t > ( handle );

}

bool platform::tcp_send ( int64_t socket, const void* data, int32_t size ) {

	if ( socket == no_socket || !winsock.ready )
		return false;

	const char* at = static_cast < const char* > ( data );

	while ( size > 0 ) {

		int sent = winsock.write ( static_cast < uintptr_t > ( socket ), at, size, 0 );

		if ( sent <= 0 )
			return false;

		at += sent;
		size -= sent;

	}

	return true;

}

int32_t platform::tcp_receive ( int64_t socket, void* out, int32_t room, int32_t timeout_ms ) {

	if ( socket == no_socket || !winsock.ready || room <= 0 )
		return -1;

	winsock_poll_entry wait = { static_cast < uintptr_t > ( socket ), 0x100, 0 };
	int ready = winsock.poll ( &wait, 1, timeout_ms );

	if ( ready < 0 )
		return -1;

	if ( ready == 0 )
		return 0;

	int got = winsock.read ( static_cast < uintptr_t > ( socket ), static_cast < char* > ( out ), room, 0 );

	return got > 0 ? got : -1;

}

void platform::tcp_close ( int64_t socket ) {

	if ( socket != no_socket && winsock.ready )
		winsock.shut ( static_cast < uintptr_t > ( socket ) );

}

#elif defined ( __linux__ )

#include "platform/syscalls/syscalls.h"

long platform::poll_socket ( int64_t socket, int16_t events, int32_t timeout_ms ) {

	socket_poll_entry wait = { static_cast < int32_t > ( socket ), events, 0 };

#if defined ( __x86_64__ )
	return kernel::call ( kernel::POLL, reinterpret_cast < long > ( &wait ), 1, timeout_ms );
#else
	kernel::time_value limit = { timeout_ms / 1000, static_cast < int64_t > ( timeout_ms % 1000 ) * 1000000 };

	return kernel::call ( kernel::POLL, reinterpret_cast < long > ( &wait ), 1, reinterpret_cast < long > ( &limit ), 0, 0 );
#endif

}

bool platform::resolve_host ( const char* host, ipv4_address& out ) {

	return parse_ipv4 ( host, out ) || loopback_name ( host, out );

}

int64_t platform::tcp_connect ( const char* host, uint16_t port, int32_t timeout_ms ) {

	ipv4_address target;

	if ( !resolve_host ( host, target ) )
		return no_socket;

	long handle = kernel::call ( kernel::SOCKET, 2, 1 | 0x800 | 0x80000, 6 );

	if ( kernel::failed ( handle ) )
		return no_socket;

	socket_address address;

	address.port = network_order ( port );

	for ( int32_t i = 0; i < 4; i++ )
		address.address [ i ] = target.octets [ i ];

	long result = kernel::call ( kernel::CONNECT, handle, reinterpret_cast < long > ( &address ), sizeof ( address ) );

	if ( kernel::failed ( result ) && result != -115 ) {

		kernel::call ( kernel::CLOSE, handle );

		return no_socket;

	}

	if ( result != 0 ) {

		long ready = poll_socket ( handle, 4, timeout_ms );
		int32_t problem = 0;
		uint32_t size = sizeof ( problem );

		kernel::call ( socket_get_option, handle, 1, 4, reinterpret_cast < long > ( &problem ), reinterpret_cast < long > ( &size ) );

		if ( ready <= 0 || problem ) {

			kernel::call ( kernel::CLOSE, handle );

			return no_socket;

		}

	}

	int32_t on = 1;

	kernel::call ( socket_set_option, handle, 6, 1, reinterpret_cast < long > ( &on ), sizeof ( on ) );

	return handle;

}

bool platform::tcp_send ( int64_t socket, const void* data, int32_t size ) {

	if ( socket == no_socket )
		return false;

	const uint8_t* at = static_cast < const uint8_t* > ( data );

	while ( size > 0 ) {

		long sent = kernel::call ( kernel::WRITE, static_cast < long > ( socket ), reinterpret_cast < long > ( at ), size );

		if ( sent == -11 ) {

			poll_socket ( socket, 4, 1000 );

			continue;

		}

		if ( sent <= 0 )
			return false;

		at += sent;
		size -= static_cast < int32_t > ( sent );

	}

	return true;

}

int32_t platform::tcp_receive ( int64_t socket, void* out, int32_t room, int32_t timeout_ms ) {

	if ( socket == no_socket || room <= 0 )
		return -1;

	long ready = poll_socket ( socket, 1, timeout_ms );

	if ( ready < 0 )
		return ready == -4 ? 0 : -1;

	if ( ready == 0 )
		return 0;

	long got = kernel::call ( kernel::READ, static_cast < long > ( socket ), reinterpret_cast < long > ( out ), room );

	if ( got == -11 )
		return 0;

	return got > 0 ? static_cast < int32_t > ( got ) : -1;

}

void platform::tcp_close ( int64_t socket ) {

	if ( socket != no_socket )
		kernel::call ( kernel::CLOSE, static_cast < long > ( socket ) );

}

#endif
