#pragma once

#include "base/types/types.h"

namespace debugger::trace {

	constexpr long TRACE_ME = 0;
	constexpr long PEEK_USER = 3;
	constexpr long POKE_USER = 6;
	constexpr long CONTINUE = 7;
	constexpr long SINGLE_STEP = 9;
	constexpr long SYSCALL = 24;
	constexpr long GET_REGISTERS = 12;
	constexpr long SET_REGISTERS = 13;
	constexpr long ATTACH = 16;
	constexpr long DETACH = 17;
	constexpr long SET_OPTIONS = 0x4200;
	constexpr long GET_EVENT = 0x4201;
	constexpr long GET_FLOATS = 14;
	constexpr long SET_FLOATS = 15;
	constexpr long GET_REGISTER_SET = 0x4204;
	constexpr long SET_REGISTER_SET = 0x4205;
	constexpr long NOTE_EXTENDED_STATE = 0x202;

	constexpr long OPTION_SYSCALL_GOOD = 0x1;
	constexpr long OPTION_FORK = 0x2;
	constexpr long OPTION_VFORK = 0x4;
	constexpr long OPTION_CLONE = 0x8;
	constexpr long OPTION_EXIT_KILL = 0x100000;

	constexpr int32_t EVENT_FORK = 1;
	constexpr int32_t EVENT_VFORK = 2;
	constexpr int32_t EVENT_CLONE = 3;
	constexpr int32_t EVENT_EXEC = 4;

	constexpr int32_t SIGNAL_ILLEGAL = 4;
	constexpr int32_t SIGNAL_TRAP = 5;
	constexpr int32_t SIGNAL_SYSCALL = 0x85;
	constexpr int32_t SIGNAL_ABORT = 6;
	constexpr int32_t SIGNAL_BUS = 7;
	constexpr int32_t SIGNAL_FLOAT = 8;
	constexpr int32_t SIGNAL_KILL = 9;
	constexpr int32_t SIGNAL_SEGMENT = 11;
	constexpr int32_t SIGNAL_CHILD = 17;
	constexpr int32_t SIGNAL_CONTINUE = 18;
	constexpr int32_t SIGNAL_STOP = 19;

	constexpr long WAIT_NOHANG = 1;
	constexpr long WAIT_ALL = 0x40000000;

	constexpr int32_t user_register_count = 27;
	constexpr uint64_t debug_register_offset = 848;

	struct user_registers {

		uint64_t value [ user_register_count ] = { };

	};

	struct wait_result {

		int32_t id = 0;
		int32_t status = 0;

	};

	inline bool exited ( int32_t status ) {

		return ( status & 0x7F ) == 0;

	}

	inline bool killed ( int32_t status ) {

		return ( status & 0x7F ) != 0 && ( status & 0xFF ) != 0x7F;

	}

	inline bool stopped ( int32_t status ) {

		return ( status & 0xFF ) == 0x7F;

	}

	inline int32_t exit_code ( int32_t status ) {

		return ( status >> 8 ) & 0xFF;

	}

	inline int32_t kill_signal ( int32_t status ) {

		return status & 0x7F;

	}

	inline int32_t stop_signal ( int32_t status ) {

		return ( status >> 8 ) & 0xFF;

	}

	inline int32_t stop_event ( int32_t status ) {

		return ( status >> 16 ) & 0xFF;

	}

	long request ( long kind, int32_t id, uint64_t address, uint64_t data );

	wait_result wait_for ( int32_t id, bool block );

	int32_t spawn ( const char* path, char* const* arguments, char* const* environment, const char* folder );

	bool signal_thread ( int32_t process, int32_t thread, int32_t number );

	bool signal_process ( int32_t process, int32_t number );

	int64_t open_memory ( int32_t process );

	void close_memory ( int64_t file );

	bool memory_read ( int64_t file, uint64_t address, void* out, size_t size );

	bool memory_write ( int64_t file, uint64_t address, const void* data, size_t size );

	bool read_registers ( int32_t thread, user_registers& out );

	bool write_registers ( int32_t thread, const user_registers& in );

	int32_t user_slot ( int32_t index );

	void to_snapshot ( const user_registers& in, uint64_t* out );

	uint64_t program_counter ( const user_registers& in );

	void set_program_counter ( user_registers& in, uint64_t value );

	bool read_debug ( int32_t thread, int32_t index, uint64_t& value );

	bool write_debug ( int32_t thread, int32_t index, uint64_t value );

	int32_t proc_path ( int32_t process, const char* leaf, char* out );

	int32_t read_proc ( int32_t process, const char* leaf, char* out, int32_t room );

	int32_t link_target ( int32_t process, const char* leaf, char* out, int32_t room );

	bool thread_of ( int32_t process, int32_t thread );

	const wchar_t* signal_name ( int32_t number );

}