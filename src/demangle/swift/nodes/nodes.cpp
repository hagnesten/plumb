#include "demangle/swift/nodes/nodes.h"

const char* demangle::swift::standard_type ( char tag, kind& type ) {

	type = kind::structure;

	switch ( tag ) {

		case 'A': return "AutoreleasingUnsafeMutablePointer";
		case 'a': return "Array";
		case 'b': return "Bool";
		case 'D': return "Dictionary";
		case 'd': return "Double";
		case 'f': return "Float";
		case 'h': return "Set";
		case 'I': return "DefaultIndices";
		case 'i': return "Int";
		case 'J': return "Character";
		case 'N': return "ClosedRange";
		case 'n': return "Range";
		case 'O': return "ObjectIdentifier";
		case 'P': return "UnsafePointer";
		case 'p': return "UnsafeMutablePointer";
		case 'R': return "UnsafeBufferPointer";
		case 'r': return "UnsafeMutableBufferPointer";
		case 'S': return "String";
		case 's': return "Substring";
		case 'u': return "UInt";
		case 'V': return "UnsafeRawPointer";
		case 'v': return "UnsafeMutableRawPointer";
		case 'W': return "UnsafeRawBufferPointer";
		case 'w': return "UnsafeMutableRawBufferPointer";
		default: break;

	}

	if ( tag == 'q' ) {

		type = kind::enumeration;

		return "Optional";

	}

	type = kind::protocol;

	switch ( tag ) {

		case 'B': return "BinaryFloatingPoint";
		case 'E': return "Encodable";
		case 'e': return "Decodable";
		case 'F': return "FloatingPoint";
		case 'G': return "RandomNumberGenerator";
		case 'H': return "Hashable";
		case 'j': return "Numeric";
		case 'K': return "BidirectionalCollection";
		case 'k': return "RandomAccessCollection";
		case 'L': return "Comparable";
		case 'l': return "Collection";
		case 'M': return "MutableCollection";
		case 'm': return "RangeReplaceableCollection";
		case 'Q': return "Equatable";
		case 'T': return "Sequence";
		case 't': return "IteratorProtocol";
		case 'U': return "UnsignedInteger";
		case 'X': return "RangeExpression";
		case 'x': return "Strideable";
		case 'Y': return "RawRepresentable";
		case 'y': return "StringProtocol";
		case 'Z': return "SignedInteger";
		case 'z': return "BinaryInteger";
		default: return nullptr;

	}

}

const char* demangle::swift::operator_character ( char tag ) {

	switch ( tag ) {

		case 'a': return "&";
		case 'c': return "@";
		case 'd': return "/";
		case 'e': return "=";
		case 'g': return ">";
		case 'l': return "<";
		case 'm': return "*";
		case 'n': return "!";
		case 'o': return "|";
		case 'p': return "+";
		case 'q': return "?";
		case 'r': return "%";
		case 's': return "-";
		case 't': return "~";
		case 'x': return "^";
		case 'z': return ".";
		default: return nullptr;

	}

}