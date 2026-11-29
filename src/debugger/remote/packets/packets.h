#pragma once

#include "base/list/list.h"

namespace debugger::remote {

	class connection {

	public:

		bool open ( const char* host, uint16_t port );

		void close ( );

		bool connected ( ) const;

		bool send ( const char* body, int32_t length );

		bool send ( const char* body );

		bool receive ( base::list < char >& out, int32_t timeout_ms );

		bool exchange ( const char* body, base::list < char >& out, int32_t timeout_ms = 4000 );

		bool interrupt ( );

		bool poll_stop ( base::list < char >& out, int32_t timeout_ms );

		void disable_acks ( );

		bool take_console ( base::list < char >& out );

		int32_t packet_size = 4096;

	private:

		bool fill ( int32_t timeout_ms );

		int32_t next_byte ( int32_t timeout_ms );

		int64_t socket = -1;
		bool acks = true;
		base::list < uint8_t > pending;
		int32_t read_at = 0;
		base::list < char > console;

	};

	struct packet_case {

		const char* wire;
		const char* body;
		bool ok;

	};

	extern const packet_case packet_cases [ ];

	extern const int32_t packet_case_count;

	int32_t hex_digit ( char value );

	bool parse_hex ( const char* text, int32_t length, uint64_t& value );

	void add_hex ( base::list < char >& out, uint64_t value );

	void add_bytes_hex ( base::list < char >& out, const void* data, int32_t size );

	int32_t decode_hex_bytes ( const char* text, int32_t length, uint8_t* out, int32_t room );

	void add_text ( base::list < char >& out, const char* text );

	bool starts ( const base::list < char >& packet, const char* text );

	void frame ( const char* body, int32_t length, base::list < char >& out );

	bool unframe ( const uint8_t* data, int32_t size, int32_t& used, base::list < char >& out, bool& checksum_ok );

	int32_t self_test ( wchar_t* report, int32_t room );

}
