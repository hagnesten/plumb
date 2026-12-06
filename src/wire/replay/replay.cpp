#include "wire/replay/replay.h"
#include "platform/network/network.h"
#include "platform/threads/threads.h"

uint32_t wire::replay_body ( void* argument ) {

	replay_job& job = *static_cast < replay_job* > ( argument );
	int64_t link = platform::tcp_connect ( job.host, job.port, replay_wait_ms );

	job.connected = link != platform::no_socket;

	if ( job.connected ) {

		uint8_t buffer [ replay_reply_room ];

		job.sent = platform::tcp_send ( link, job.frame.data ( ), job.frame.count ( ) );

		int32_t got = job.sent ? platform::tcp_receive ( link, buffer, replay_reply_room, replay_wait_ms ) : 0;

		for ( int32_t i = 0; i < got; i++ )
			job.reply.push ( buffer [ i ] );

		job.closed = job.sent && got <= 0;
		platform::tcp_close ( link );

	}

	job.state = 2;

	return 0;

}

bool wire::start_replay ( replay_job& job, const char* host, uint16_t port, const uint8_t* frame, int32_t size ) {

	if ( job.state == 1 || size <= 0 )
		return false;

	int32_t i = 0;

	for ( ; host [ i ] && i < 63; i++ )
		job.host [ i ] = host [ i ];

	job.host [ i ] = 0;
	job.port = port;
	job.frame.clear ( );
	job.reply.clear ( );
	job.connected = false;
	job.sent = false;
	job.closed = false;

	for ( int32_t k = 0; k < size; k++ )
		job.frame.push ( frame [ k ] );

	job.state = 1;

	void* thread = platform::start_thread ( replay_body, &job );

	if ( !thread ) {

		job.state = 0;

		return false;

	}

	return true;

}

bool wire::parse_target ( const wchar_t* text, char* host, int32_t room, uint16_t& port ) {

	int32_t i = 0;
	int32_t length = 0;

	while ( text [ length ] )
		length++;

	int32_t colon = -1;

	for ( int32_t k = 0; k < length; k++ ) {

		if ( text [ k ] == L':' )
			colon = k;

	}

	int32_t end = colon >= 0 ? colon : length;

	for ( ; i < end && i < room - 1; i++ )
		host [ i ] = static_cast < char > ( text [ i ] );

	host [ i ] = 0;
	port = 0;

	if ( colon < 0 || colon + 1 >= length )
		return false;

	uint32_t value = 0;

	for ( int32_t k = colon + 1; k < length; k++ ) {

		if ( text [ k ] < L'0' || text [ k ] > L'9' )
			return false;

		value = value * 10 + static_cast < uint32_t > ( text [ k ] - L'0' );

		if ( value > 65535 )
			return false;

	}

	port = static_cast < uint16_t > ( value );

	return i > 0 && port > 0;

}