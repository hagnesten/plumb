#pragma once

#include "loader/binary/binary.h"
#include "loader/il2cpp/metadata/metadata.h"

namespace loader {

	struct il2cpp_registration {

		uint64_t address = 0;
		uint64_t types = 0;
		uint64_t field_offsets = 0;
		uint64_t sizes = 0;
		int32_t type_count = 0;
		int32_t definition_count = 0;

	};

	struct il2cpp_type_ref {

		uint64_t address = 0;
		uint64_t data = 0;
		uint16_t attrs = 0;
		uint8_t kind = 0;
		bool byref = false;

	};

	struct il2cpp_typing {

		const binary* file = nullptr;
		const il2cpp_metadata* m = nullptr;
		il2cpp_registration registration;
		uint32_t width = 8;

	};

	enum il2cpp_kind : uint8_t {

		IL2CPP_VOID = 0x01,
		IL2CPP_BOOLEAN = 0x02,
		IL2CPP_CHAR = 0x03,
		IL2CPP_I1 = 0x04,
		IL2CPP_U1 = 0x05,
		IL2CPP_I2 = 0x06,
		IL2CPP_U2 = 0x07,
		IL2CPP_I4 = 0x08,
		IL2CPP_U4 = 0x09,
		IL2CPP_I8 = 0x0A,
		IL2CPP_U8 = 0x0B,
		IL2CPP_R4 = 0x0C,
		IL2CPP_R8 = 0x0D,
		IL2CPP_STRING = 0x0E,
		IL2CPP_PTR = 0x0F,
		IL2CPP_VALUETYPE = 0x11,
		IL2CPP_CLASS = 0x12,
		IL2CPP_VAR = 0x13,
		IL2CPP_ARRAY = 0x14,
		IL2CPP_GENERICINST = 0x15,
		IL2CPP_TYPEDBYREF = 0x16,
		IL2CPP_I = 0x18,
		IL2CPP_U = 0x19,
		IL2CPP_FNPTR = 0x1B,
		IL2CPP_OBJECT = 0x1C,
		IL2CPP_SZARRAY = 0x1D,
		IL2CPP_MVAR = 0x1E,

	};

	bool il2cpp_find_registration ( const binary& file, const il2cpp_metadata& m, il2cpp_registration& out );

	bool il2cpp_read_type ( const il2cpp_typing& t, uint64_t address, il2cpp_type_ref& out );

	bool il2cpp_type_at ( const il2cpp_typing& t, int32_t index, il2cpp_type_ref& out );

	int32_t il2cpp_definition_of ( const il2cpp_typing& t, const il2cpp_type_ref& type );

	void il2cpp_identifier ( const char* text, base::writer& out );

	void il2cpp_class_name ( const il2cpp_typing& t, int32_t definition, bool space, base::writer& out );

	int32_t il2cpp_value_size ( const il2cpp_typing& t, int32_t definition );

	bool il2cpp_by_value ( const il2cpp_typing& t, const il2cpp_type_ref& type, int32_t& size );

	bool il2cpp_c_type ( const il2cpp_typing& t, const il2cpp_type_ref& type, base::writer& out, int32_t depth );

	bool il2cpp_method_name ( const il2cpp_typing& t, int32_t definition, int32_t method, base::writer& out );

	bool il2cpp_prototype ( const il2cpp_typing& t, int32_t definition, int32_t method, base::writer& out );

	int32_t il2cpp_records ( const il2cpp_typing& t, base::list < declared_record >& out );

}