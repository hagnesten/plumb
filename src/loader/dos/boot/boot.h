#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct boot_partition {

		uint8_t status = 0;
		uint8_t type = 0;
		uint32_t start = 0;
		uint32_t sectors = 0;

	};

	struct boot_type {

		uint8_t id;
		const wchar_t* name;

	};

	enum class boot_kind : uint8_t {

		PLAIN,
		MASTER,
		FAT,
		FAT32,
		NTFS,

	};

	extern const boot_type boot_types [ ];

	extern const int32_t boot_type_count;

	extern const wchar_t* const boot_images [ ];

	extern const int32_t boot_image_count;

	constexpr uint64_t boot_origin = 0x7C00;

	const wchar_t* boot_type_name ( uint8_t id );

	bool boot_signed ( const binary& file );

	bool boot_named ( const binary& file );

	boot_kind boot_classify ( const binary& file, uint64_t& parameters_end );

	int32_t boot_read_partitions ( const binary& file, boot_partition* out );

	void boot_label ( binary& file, const wchar_t* name, uint64_t address );

	void boot_volume_notes ( binary& file, boot_kind shape );

	void boot_partition_notes ( binary& file, const boot_partition* parts );

	bool boot_parse ( binary& file );

}
