#include "assets/bc7_encode/bc7_encode.h"
#include "assets/bcn/bcn.h"
#include "platform/threads/threads.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

void assets::write_bits ( bc7_bit_writer& writer, uint32_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( ( value >> i ) & 1 )
			writer.data [ ( writer.at + i ) >> 3 ] |= static_cast < uint8_t > ( 1 << ( ( writer.at + i ) & 7 ) );

	}

	writer.at += count;

}

int32_t assets::bc7_expand ( int32_t value, int32_t bits, int32_t pbit ) {

	if ( bits <= 0 )
		return 255;

	if ( pbit >= 0 ) {

		value = ( value << 1 ) | pbit;
		bits++;

	}

	value <<= 8 - bits;

	return value | ( value >> bits );

}

const uint8_t* assets::bc7_weight_table ( int32_t bits ) {

	return bits == 2 ? bc7_weights_two : ( bits == 3 ? bc7_weights_three : bc7_weights_four );

}

uint32_t assets::bc7_fit_part ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, const bc7_part& part, const float* low, const float* high, int32_t* end_a, int32_t* end_b, int32_t& pbit_a, int32_t& pbit_b, int32_t* indices ) {

	int32_t combos = part.pbit_kind == 1 ? 4 : ( part.pbit_kind == 2 ? 2 : 1 );
	int32_t levels = 1 << part.index_bits;
	const uint8_t* weights = bc7_weight_table ( part.index_bits );
	int32_t top = ( 1 << part.bits ) - 1;
	uint32_t best = 0xFFFFFFFFu;

	for ( int32_t combo = 0; combo < combos; combo++ ) {

		int32_t pa = part.pbit_kind == 0 ? -1 : ( combo & 1 );
		int32_t pb = part.pbit_kind == 0 ? -1 : ( part.pbit_kind == 2 ? pa : ( combo >> 1 ) );
		int32_t qa [ 4 ] = { };
		int32_t qb [ 4 ] = { };
		int32_t xa [ 4 ] = { };
		int32_t xb [ 4 ] = { };

		for ( int32_t c = part.first; c <= part.last; c++ ) {

			for ( int32_t side = 0; side < 2; side++ ) {

				float target = side == 0 ? low [ c ] : high [ c ];
				int32_t pbit = side == 0 ? pa : pb;
				int32_t full_bits = part.bits + ( pbit >= 0 ? 1 : 0 );
				float scaled = target * static_cast < float > ( ( 1 << full_bits ) - 1 ) / 255.0f;
				int32_t guess = pbit >= 0 ? math::floor_int ( ( scaled - static_cast < float > ( pbit ) ) * 0.5f ) : math::floor_int ( scaled );
				int32_t chosen = 0;
				float chosen_error = 1e9f;

				for ( int32_t q = guess - 1; q <= guess + 2; q++ ) {

					int32_t value = base::clamp ( q, 0, top );
					float difference = static_cast < float > ( bc7_expand ( value, part.bits, pbit ) ) - target;
					float error = difference * difference;

					if ( error < chosen_error ) {

						chosen_error = error;
						chosen = value;

					}

				}

				if ( side == 0 ) {

					qa [ c ] = chosen;
					xa [ c ] = bc7_expand ( chosen, part.bits, pbit );

				} else {

					qb [ c ] = chosen;
					xb [ c ] = bc7_expand ( chosen, part.bits, pbit );

				}

			}

		}

		int32_t palette [ 16 ] [ 4 ] = { };

		for ( int32_t k = 0; k < levels; k++ )
			for ( int32_t c = part.first; c <= part.last; c++ )
				palette [ k ] [ c ] = bc7_interpolate ( xa [ c ], xb [ c ], weights [ k ] );

		uint32_t total = 0;
		int32_t picked [ 16 ] = { };

		for ( int32_t m = 0; m < count && total < best; m++ ) {

			const int32_t* p = pixels [ members [ m ] ];
			uint32_t pixel_best = 0xFFFFFFFFu;

			for ( int32_t k = 0; k < levels; k++ ) {

				uint32_t error = 0;

				for ( int32_t c = part.first; c <= part.last; c++ ) {

					int32_t d = palette [ k ] [ c ] - p [ c ];

					error += static_cast < uint32_t > ( d * d );

				}

				if ( error < pixel_best ) {

					pixel_best = error;
					picked [ m ] = k;

				}

			}

			total += pixel_best;

		}

		if ( total >= best )
			continue;

		best = total;
		pbit_a = pa < 0 ? 0 : pa;
		pbit_b = pb < 0 ? 0 : pb;

		for ( int32_t c = part.first; c <= part.last; c++ ) {

			end_a [ c ] = qa [ c ];
			end_b [ c ] = qb [ c ];

		}

		for ( int32_t m = 0; m < count; m++ )
			indices [ members [ m ] ] = picked [ m ];

	}

	return best;

}

void assets::bc7_principal_line ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, int32_t first, int32_t last, float* low, float* high ) {

	float mean [ 4 ] = { };
	float lowest [ 4 ] = { 255.0f, 255.0f, 255.0f, 255.0f };
	float highest [ 4 ] = { };

	for ( int32_t m = 0; m < count; m++ ) {

		for ( int32_t c = first; c <= last; c++ ) {

			float v = static_cast < float > ( pixels [ members [ m ] ] [ c ] );

			mean [ c ] += v;
			lowest [ c ] = base::min ( lowest [ c ], v );
			highest [ c ] = base::max ( highest [ c ], v );

		}

	}

	for ( int32_t c = first; c <= last; c++ )
		mean [ c ] /= static_cast < float > ( count > 0 ? count : 1 );

	float scatter [ 4 ] [ 4 ] = { };

	for ( int32_t m = 0; m < count; m++ ) {

		float d [ 4 ] = { };

		for ( int32_t c = first; c <= last; c++ )
			d [ c ] = static_cast < float > ( pixels [ members [ m ] ] [ c ] ) - mean [ c ];

		for ( int32_t a = first; a <= last; a++ )
			for ( int32_t b = first; b <= last; b++ )
				scatter [ a ] [ b ] += d [ a ] * d [ b ];

	}

	float axis [ 4 ] = { };

	for ( int32_t c = first; c <= last; c++ )
		axis [ c ] = highest [ c ] - lowest [ c ];

	for ( int32_t step = 0; step < 8; step++ ) {

		float next [ 4 ] = { };
		float length = 0.0f;

		for ( int32_t a = first; a <= last; a++ ) {

			for ( int32_t b = first; b <= last; b++ )
				next [ a ] += scatter [ a ] [ b ] * axis [ b ];

			length = base::max ( length, next [ a ] < 0.0f ? -next [ a ] : next [ a ] );

		}

		if ( length <= 0.0f )
			break;

		for ( int32_t c = first; c <= last; c++ )
			axis [ c ] = next [ c ] / length;

	}

	float norm = 0.0f;

	for ( int32_t c = first; c <= last; c++ )
		norm += axis [ c ] * axis [ c ];

	if ( norm <= 0.0f ) {

		for ( int32_t c = first; c <= last; c++ ) {

			low [ c ] = mean [ c ];
			high [ c ] = mean [ c ];

		}

		return;

	}

	norm = math::sqrt ( norm );

	for ( int32_t c = first; c <= last; c++ )
		axis [ c ] /= norm;

	float least = 0.0f;
	float most = 0.0f;

	for ( int32_t m = 0; m < count; m++ ) {

		float t = 0.0f;

		for ( int32_t c = first; c <= last; c++ )
			t += ( static_cast < float > ( pixels [ members [ m ] ] [ c ] ) - mean [ c ] ) * axis [ c ];

		least = m == 0 ? t : base::min ( least, t );
		most = m == 0 ? t : base::max ( most, t );

	}

	for ( int32_t c = first; c <= last; c++ ) {

		low [ c ] = base::clamp ( mean [ c ] + axis [ c ] * least, 0.0f, 255.0f );
		high [ c ] = base::clamp ( mean [ c ] + axis [ c ] * most, 0.0f, 255.0f );

	}

}

void assets::bc7_least_squares ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, int32_t first, int32_t last, const int32_t* indices, int32_t index_bits, float* low, float* high ) {

	const uint8_t* weights = bc7_weight_table ( index_bits );
	float aa = 0.0f;
	float ab = 0.0f;
	float bb = 0.0f;
	float xa [ 4 ] = { };
	float xb [ 4 ] = { };

	for ( int32_t m = 0; m < count; m++ ) {

		float w = static_cast < float > ( weights [ indices [ members [ m ] ] ] ) / 64.0f;
		float v = 1.0f - w;

		aa += v * v;
		ab += v * w;
		bb += w * w;

		for ( int32_t c = first; c <= last; c++ ) {

			xa [ c ] += v * static_cast < float > ( pixels [ members [ m ] ] [ c ] );
			xb [ c ] += w * static_cast < float > ( pixels [ members [ m ] ] [ c ] );

		}

	}

	float determinant = aa * bb - ab * ab;

	if ( determinant < 1e-5f && determinant > -1e-5f )
		return;

	for ( int32_t c = first; c <= last; c++ ) {

		low [ c ] = base::clamp ( ( bb * xa [ c ] - ab * xb [ c ] ) / determinant, 0.0f, 255.0f );
		high [ c ] = base::clamp ( ( aa * xb [ c ] - ab * xa [ c ] ) / determinant, 0.0f, 255.0f );

	}

}

uint32_t assets::bc7_line_residual ( const int32_t pixels [ 16 ] [ 4 ], const int32_t* members, int32_t count, int32_t channels ) {

	if ( count < 2 )
		return 0;

	float mean [ 4 ] = { };

	for ( int32_t m = 0; m < count; m++ )
		for ( int32_t c = 0; c < channels; c++ )
			mean [ c ] += static_cast < float > ( pixels [ members [ m ] ] [ c ] );

	for ( int32_t c = 0; c < channels; c++ )
		mean [ c ] /= static_cast < float > ( count );

	float scatter [ 4 ] [ 4 ] = { };

	for ( int32_t m = 0; m < count; m++ ) {

		float d [ 4 ] = { };

		for ( int32_t c = 0; c < channels; c++ )
			d [ c ] = static_cast < float > ( pixels [ members [ m ] ] [ c ] ) - mean [ c ];

		for ( int32_t a = 0; a < channels; a++ )
			for ( int32_t b = a; b < channels; b++ )
				scatter [ a ] [ b ] += d [ a ] * d [ b ];

	}

	float trace = 0.0f;

	for ( int32_t a = 0; a < channels; a++ ) {

		trace += scatter [ a ] [ a ];

		for ( int32_t b = 0; b < a; b++ )
			scatter [ a ] [ b ] = scatter [ b ] [ a ];

	}

	float axis [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float lambda = 0.0f;

	for ( int32_t step = 0; step < 6; step++ ) {

		float next [ 4 ] = { };
		float length = 0.0f;

		for ( int32_t a = 0; a < channels; a++ ) {

			for ( int32_t b = 0; b < channels; b++ )
				next [ a ] += scatter [ a ] [ b ] * axis [ b ];

			length += next [ a ] * next [ a ];

		}

		if ( length <= 0.0f )
			break;

		length = math::sqrt ( length );

		for ( int32_t c = 0; c < channels; c++ )
			axis [ c ] = next [ c ] / length;

		lambda = length;

	}

	float norm = 0.0f;

	for ( int32_t c = 0; c < channels; c++ )
		norm += axis [ c ] * axis [ c ];

	if ( norm > 0.0f ) {

		float along = 0.0f;

		for ( int32_t a = 0; a < channels; a++ )
			for ( int32_t b = 0; b < channels; b++ )
				along += axis [ a ] * scatter [ a ] [ b ] * axis [ b ];

		lambda = along / norm;

	}

	float residual = trace - lambda;

	return residual > 0.0f ? static_cast < uint32_t > ( residual + 0.5f ) : 0;

}

void assets::bc7_best_partitions ( const int32_t pixels [ 16 ] [ 4 ], int32_t subsets, int32_t partitions, int32_t channels, int32_t wanted, int32_t* out, int32_t& found ) {

	uint32_t scores [ bc7_encode_most_partitions ] = { };

	found = 0;
	wanted = base::clamp ( wanted, 1, bc7_encode_most_partitions );

	for ( int32_t partition = 0; partition < partitions; partition++ ) {

		uint32_t score = 0;

		for ( int32_t s = 0; s < subsets; s++ ) {

			int32_t members [ 16 ] = { };
			int32_t count = 0;

			for ( int32_t i = 0; i < 16; i++ )
				if ( bc7_subset_of ( subsets, partition, i ) == s )
					members [ count++ ] = i;

			score += bc7_line_residual ( pixels, members, count, channels );

		}

		int32_t at = found;

		while ( at > 0 && scores [ at - 1 ] > score )
			at--;

		if ( at >= wanted )
			continue;

		for ( int32_t k = base::min ( found, wanted - 1 ); k > at; k-- ) {

			scores [ k ] = scores [ k - 1 ];
			out [ k ] = out [ k - 1 ];

		}

		scores [ at ] = score;
		out [ at ] = partition;
		found = base::min ( found + 1, wanted );

	}

}

bool assets::bc7_try_mode ( const int32_t pixels [ 16 ] [ 4 ], int32_t mode, int32_t partition, int32_t rotation, int32_t selector, const bc7_encode_settings& settings, bc7_fit& out ) {

	const bc7_mode& info = bc7_modes [ mode ];
	int32_t work [ 16 ] [ 4 ] = { };

	for ( int32_t i = 0; i < 16; i++ ) {

		for ( int32_t c = 0; c < 4; c++ )
			work [ i ] [ c ] = pixels [ i ] [ c ];

		if ( rotation > 0 ) {

			work [ i ] [ 3 ] = pixels [ i ] [ rotation - 1 ];
			work [ i ] [ rotation - 1 ] = pixels [ i ] [ 3 ];

		}

	}

	bc7_fit fit;
	bc7_part parts [ 2 ];
	int32_t part_count = 1;

	fit.mode = mode;
	fit.partition = partition;
	fit.rotation = rotation;
	fit.selector = selector;

	if ( info.second_index_bits ) {

		parts [ 0 ].first = 0;
		parts [ 0 ].last = 2;
		parts [ 0 ].bits = info.color_bits;
		parts [ 0 ].index_bits = selector ? info.second_index_bits : info.index_bits;
		parts [ 1 ].first = 3;
		parts [ 1 ].last = 3;
		parts [ 1 ].bits = info.alpha_bits;
		parts [ 1 ].index_bits = selector ? info.index_bits : info.second_index_bits;
		part_count = 2;

	} else {

		parts [ 0 ].first = 0;
		parts [ 0 ].last = info.alpha_bits ? 3 : 2;
		parts [ 0 ].bits = info.color_bits;
		parts [ 0 ].pbit_kind = info.endpoint_pbits ? 1 : ( info.shared_pbits ? 2 : 0 );
		parts [ 0 ].index_bits = info.index_bits;

	}

	uint32_t total = 0;

	if ( !info.alpha_bits ) {

		for ( int32_t i = 0; i < 16; i++ ) {

			int32_t d = 255 - work [ i ] [ 3 ];

			total += static_cast < uint32_t > ( d * d );

		}

	}

	for ( int32_t s = 0; s < info.subsets; s++ ) {

		int32_t members [ 16 ] = { };
		int32_t count = 0;

		for ( int32_t i = 0; i < 16; i++ )
			if ( bc7_subset_of ( info.subsets, partition, i ) == s )
				members [ count++ ] = i;

		if ( !count )
			continue;

		for ( int32_t k = 0; k < part_count; k++ ) {

			const bc7_part& part = parts [ k ];
			float low [ 4 ] = { };
			float high [ 4 ] = { };
			int32_t end_a [ 4 ] = { };
			int32_t end_b [ 4 ] = { };
			int32_t pbit_a = 0;
			int32_t pbit_b = 0;
			int32_t indices [ 16 ] = { };

			bc7_principal_line ( work, members, count, part.first, part.last, low, high );

			uint32_t error = bc7_fit_part ( work, members, count, part, low, high, end_a, end_b, pbit_a, pbit_b, indices );

			for ( int32_t pass = 0; pass < settings.refine && error > 0; pass++ ) {

				int32_t try_a [ 4 ] = { };
				int32_t try_b [ 4 ] = { };
				int32_t try_pa = 0;
				int32_t try_pb = 0;
				int32_t try_indices [ 16 ] = { };

				bc7_least_squares ( work, members, count, part.first, part.last, indices, part.index_bits, low, high );

				uint32_t again = bc7_fit_part ( work, members, count, part, low, high, try_a, try_b, try_pa, try_pb, try_indices );

				if ( again >= error )
					break;

				error = again;
				pbit_a = try_pa;
				pbit_b = try_pb;

				for ( int32_t c = part.first; c <= part.last; c++ ) {

					end_a [ c ] = try_a [ c ];
					end_b [ c ] = try_b [ c ];

				}

				for ( int32_t m = 0; m < count; m++ )
					indices [ members [ m ] ] = try_indices [ members [ m ] ];

			}

			float step = 255.0f / static_cast < float > ( ( 1 << ( part.bits + ( part.pbit_kind ? 1 : 0 ) ) ) - 1 );

			for ( int32_t c = part.first; c <= part.last; c++ ) {

				low [ c ] = static_cast < float > ( bc7_expand ( end_a [ c ], part.bits, part.pbit_kind ? pbit_a : -1 ) );
				high [ c ] = static_cast < float > ( bc7_expand ( end_b [ c ], part.bits, part.pbit_kind ? pbit_b : -1 ) );

			}

			for ( int32_t move = 0; move < settings.jitter && error > 0; move++ ) {

				int32_t side = move & 1;
				int32_t c = part.first + ( ( move >> 2 ) % ( part.last - part.first + 1 ) );
				float* target = side ? high : low;
				float keep = target [ c ];
				int32_t try_a [ 4 ] = { };
				int32_t try_b [ 4 ] = { };
				int32_t try_pa = 0;
				int32_t try_pb = 0;
				int32_t try_indices [ 16 ] = { };

				target [ c ] = base::clamp ( keep + ( move & 2 ? step : -step ), 0.0f, 255.0f );

				uint32_t again = bc7_fit_part ( work, members, count, part, low, high, try_a, try_b, try_pa, try_pb, try_indices );

				if ( again >= error ) {

					target [ c ] = keep;
					continue;

				}

				error = again;
				pbit_a = try_pa;
				pbit_b = try_pb;

				for ( int32_t k2 = part.first; k2 <= part.last; k2++ ) {

					end_a [ k2 ] = try_a [ k2 ];
					end_b [ k2 ] = try_b [ k2 ];

				}

				for ( int32_t m = 0; m < count; m++ )
					indices [ members [ m ] ] = try_indices [ members [ m ] ];

			}

			for ( int32_t c = part.first; c <= part.last; c++ ) {

				fit.endpoints [ s * 2 ] [ c ] = end_a [ c ];
				fit.endpoints [ s * 2 + 1 ] [ c ] = end_b [ c ];

			}

			if ( part.pbit_kind ) {

				fit.pbits [ s * 2 ] = pbit_a;
				fit.pbits [ s * 2 + 1 ] = pbit_b;

			}

			bool to_primary = part_count == 1 || ( k == 0 ? !selector : selector );

			for ( int32_t m = 0; m < count; m++ ) {

				if ( to_primary )
					fit.primary [ members [ m ] ] = indices [ members [ m ] ];
				else
					fit.secondary [ members [ m ] ] = indices [ members [ m ] ];

			}

			total += error;

		}

	}

	fit.error = total;

	if ( total >= out.error )
		return false;

	out = fit;

	return true;

}

bool assets::bc7_solid_pair ( int32_t value, int32_t bits, int32_t pbit_a, int32_t pbit_b, int32_t weight, int32_t& end_a, int32_t& end_b ) {

	int32_t top = ( 1 << bits ) - 1;
	int32_t center = ( value * top + 127 ) / 255;

	for ( int32_t a = base::max ( center - 3, 0 ); a <= base::min ( center + 3, top ); a++ ) {

		for ( int32_t b = base::max ( center - 3, 0 ); b <= base::min ( center + 3, top ); b++ ) {

			if ( bc7_interpolate ( bc7_expand ( a, bits, pbit_a ), bc7_expand ( b, bits, pbit_b ), weight ) != value )
				continue;

			end_a = a;
			end_b = b;

			return true;

		}

	}

	return false;

}

bool assets::bc7_solid ( const int32_t* color, bc7_fit& out ) {

	for ( int32_t combo = 0; combo < 4; combo++ ) {

		for ( int32_t k = 0; k < 16; k++ ) {

			bc7_fit fit;
			bool found = true;

			fit.mode = 6;
			fit.pbits [ 0 ] = combo & 1;
			fit.pbits [ 1 ] = combo >> 1;

			for ( int32_t c = 0; c < 4 && found; c++ )
				found = bc7_solid_pair ( color [ c ], 7, fit.pbits [ 0 ], fit.pbits [ 1 ], bc7_weights_four [ k ], fit.endpoints [ 0 ] [ c ], fit.endpoints [ 1 ] [ c ] );

			if ( !found )
				continue;

			for ( int32_t i = 0; i < 16; i++ )
				fit.primary [ i ] = k;

			fit.error = 0;
			out = fit;

			return true;

		}

	}

	for ( int32_t k = 0; k < 4; k++ ) {

		bc7_fit fit;
		bool found = true;

		fit.mode = 5;

		for ( int32_t c = 0; c < 3 && found; c++ )
			found = bc7_solid_pair ( color [ c ], 7, -1, -1, bc7_weights_two [ k ], fit.endpoints [ 0 ] [ c ], fit.endpoints [ 1 ] [ c ] );

		if ( !found )
			continue;

		fit.endpoints [ 0 ] [ 3 ] = color [ 3 ];
		fit.endpoints [ 1 ] [ 3 ] = color [ 3 ];

		for ( int32_t i = 0; i < 16; i++ )
			fit.primary [ i ] = k;

		fit.error = 0;
		out = fit;

		return true;

	}

	return false;

}

void assets::bc7_fix_anchors ( bc7_fit& fit ) {

	const bc7_mode& info = bc7_modes [ fit.mode ];
	int32_t primary_top = ( 1 << info.index_bits ) - 1;
	int32_t primary_first = 0;
	int32_t primary_last = 3;

	if ( info.second_index_bits ) {

		primary_first = fit.selector ? 3 : 0;
		primary_last = fit.selector ? 3 : 2;

	}

	for ( int32_t s = 0; s < info.subsets; s++ ) {

		int32_t anchor = 0;

		if ( s == 1 )
			anchor = info.subsets == 2 ? bc7_anchor_two [ fit.partition ] : bc7_anchor_three_second [ fit.partition ];
		else if ( s == 2 )
			anchor = bc7_anchor_three_third [ fit.partition ];

		if ( fit.primary [ anchor ] <= primary_top >> 1 )
			continue;

		for ( int32_t c = primary_first; c <= primary_last; c++ )
			base::swap ( fit.endpoints [ s * 2 ] [ c ], fit.endpoints [ s * 2 + 1 ] [ c ] );

		if ( !info.second_index_bits )
			base::swap ( fit.pbits [ s * 2 ], fit.pbits [ s * 2 + 1 ] );

		for ( int32_t i = 0; i < 16; i++ )
			if ( bc7_subset_of ( info.subsets, fit.partition, i ) == s )
				fit.primary [ i ] = primary_top - fit.primary [ i ];

	}

	if ( !info.second_index_bits )
		return;

	int32_t secondary_top = ( 1 << info.second_index_bits ) - 1;

	if ( fit.secondary [ 0 ] <= secondary_top >> 1 )
		return;

	int32_t first = fit.selector ? 0 : 3;
	int32_t last = fit.selector ? 2 : 3;

	for ( int32_t c = first; c <= last; c++ )
		base::swap ( fit.endpoints [ 0 ] [ c ], fit.endpoints [ 1 ] [ c ] );

	for ( int32_t i = 0; i < 16; i++ )
		fit.secondary [ i ] = secondary_top - fit.secondary [ i ];

}

void assets::bc7_pack ( const bc7_fit& fit, uint8_t* block ) {

	const bc7_mode& info = bc7_modes [ fit.mode ];
	bc7_bit_writer writer;
	int32_t ends = info.subsets * 2;

	for ( int32_t i = 0; i < 16; i++ )
		block [ i ] = 0;

	writer.data = block;
	write_bits ( writer, 1u << fit.mode, fit.mode + 1 );
	write_bits ( writer, static_cast < uint32_t > ( fit.partition ), info.partition_bits );
	write_bits ( writer, static_cast < uint32_t > ( fit.rotation ), info.rotation_bits );
	write_bits ( writer, static_cast < uint32_t > ( fit.selector ), info.selector_bits );

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t e = 0; e < ends; e++ )
			write_bits ( writer, static_cast < uint32_t > ( fit.endpoints [ e ] [ c ] ), info.color_bits );

	for ( int32_t e = 0; e < ends && info.alpha_bits; e++ )
		write_bits ( writer, static_cast < uint32_t > ( fit.endpoints [ e ] [ 3 ] ), info.alpha_bits );

	if ( info.endpoint_pbits ) {

		for ( int32_t e = 0; e < ends; e++ )
			write_bits ( writer, static_cast < uint32_t > ( fit.pbits [ e ] ), 1 );

	} else if ( info.shared_pbits ) {

		for ( int32_t s = 0; s < info.subsets; s++ )
			write_bits ( writer, static_cast < uint32_t > ( fit.pbits [ s * 2 ] ), 1 );

	}

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t subset = bc7_subset_of ( info.subsets, fit.partition, i );
		bool anchor = i == 0 || ( info.subsets > 1 && bc7_is_anchor ( info.subsets, fit.partition, i ) && subset > 0 );

		write_bits ( writer, static_cast < uint32_t > ( fit.primary [ i ] ), anchor ? info.index_bits - 1 : info.index_bits );

	}

	for ( int32_t i = 0; i < 16 && info.second_index_bits; i++ )
		write_bits ( writer, static_cast < uint32_t > ( fit.secondary [ i ] ), i == 0 ? info.second_index_bits - 1 : info.second_index_bits );

}

uint32_t assets::bc7_block_error ( const uint8_t* rgba, const uint8_t* block ) {

	uint8_t decoded [ 64 ];
	uint32_t total = 0;

	decode_bc7_block ( block, decoded );

	for ( int32_t i = 0; i < 64; i++ ) {

		int32_t d = static_cast < int32_t > ( decoded [ i ] ) - static_cast < int32_t > ( rgba [ i ] );

		total += static_cast < uint32_t > ( d * d );

	}

	return total;

}

void assets::encode_bc7_block ( const uint8_t* rgba, const bc7_encode_settings& settings, uint8_t* block ) {

	int32_t pixels [ 16 ] [ 4 ] = { };
	bool opaque = true;
	bool solid = true;

	for ( int32_t i = 0; i < 16; i++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			pixels [ i ] [ c ] = rgba [ i * 4 + c ];
			solid = solid && rgba [ i * 4 + c ] == rgba [ c ];

		}

		opaque = opaque && rgba [ i * 4 + 3 ] == 255;

	}

	bc7_fit best;

	if ( solid && bc7_solid ( pixels [ 0 ], best ) ) {

		bc7_fix_anchors ( best );
		bc7_pack ( best, block );

		return;

	}

	bc7_try_mode ( pixels, 6, 0, 0, 0, settings, best );

	if ( settings.separate_alpha && best.error > 0 ) {

		for ( int32_t rotation = 0; rotation < 4 && best.error > 0; rotation++ ) {

			if ( opaque && rotation == 0 )
				continue;

			bc7_try_mode ( pixels, 5, 0, rotation, 0, settings, best );

			for ( int32_t selector = 0; selector < 2 && best.error > 0; selector++ )
				bc7_try_mode ( pixels, 4, 0, rotation, selector, settings, best );

		}

	}

	if ( settings.partitioned && best.error > 0 ) {

		int32_t partitions [ bc7_encode_most_partitions ] = { };
		int32_t found = 0;

		bc7_best_partitions ( pixels, 2, 64, opaque ? 3 : 4, settings.partitions, partitions, found );

		for ( int32_t k = 0; k < found && best.error > 0; k++ ) {

			if ( opaque ) {

				bc7_try_mode ( pixels, 1, partitions [ k ], 0, 0, settings, best );
				bc7_try_mode ( pixels, 3, partitions [ k ], 0, 0, settings, best );

			} else
				bc7_try_mode ( pixels, 7, partitions [ k ], 0, 0, settings, best );

		}

	}

	if ( settings.partitioned && settings.three_subsets && opaque && best.error > 0 ) {

		int32_t partitions [ bc7_encode_most_partitions ] = { };
		int32_t found = 0;

		bc7_best_partitions ( pixels, 3, 64, 3, settings.partitions, partitions, found );

		for ( int32_t k = 0; k < found && best.error > 0; k++ ) {

			bc7_try_mode ( pixels, 2, partitions [ k ], 0, 0, settings, best );

			if ( partitions [ k ] < 16 )
				bc7_try_mode ( pixels, 0, partitions [ k ], 0, 0, settings, best );

		}

	}

	bc7_fix_anchors ( best );
	bc7_pack ( best, block );

}

void assets::bc7_encode_rows ( bc7_image_job& job ) {

	for ( ;; ) {

		long row = __atomic_fetch_add ( &job.next_row, 1, __ATOMIC_RELAXED );

		if ( row >= job.blocks_y )
			return;

		for ( int32_t bx = 0; bx < job.blocks_x; bx++ ) {

			uint8_t pixels [ 64 ];

			for ( int32_t py = 0; py < 4; py++ ) {

				int32_t y = base::min ( static_cast < int32_t > ( row ) * 4 + py, job.height - 1 );

				for ( int32_t px = 0; px < 4; px++ ) {

					int32_t x = base::min ( bx * 4 + px, job.width - 1 );
					const uint8_t* from = job.rgba + ( static_cast < size_t > ( y ) * static_cast < size_t > ( job.width ) + static_cast < size_t > ( x ) ) * 4;

					for ( int32_t c = 0; c < 4; c++ )
						pixels [ ( py * 4 + px ) * 4 + c ] = from [ c ];

				}

			}

			encode_bc7_block ( pixels, *job.settings, job.out + ( static_cast < size_t > ( row ) * static_cast < size_t > ( job.blocks_x ) + static_cast < size_t > ( bx ) ) * 16 );

		}

	}

}

uint32_t assets::bc7_encode_worker ( void* argument ) {

	bc7_encode_rows ( *static_cast < bc7_image_job* > ( argument ) );

	return 0;

}

void assets::encode_bc7_image ( const uint8_t* rgba, int32_t width, int32_t height, const bc7_encode_settings& settings, base::list < uint8_t >& out ) {

	bc7_image_job job;

	job.rgba = rgba;
	job.width = width;
	job.height = height;
	job.blocks_x = ( width + 3 ) / 4;
	job.blocks_y = ( height + 3 ) / 4;
	job.settings = &settings;
	out.fill ( static_cast < size_t > ( job.blocks_x ) * static_cast < size_t > ( job.blocks_y ) * 16, 0 );
	job.out = out.data ( );

	int32_t count = base::clamp ( base::min ( platform::processors ( ), job.blocks_y / 4 ), 1, 64 );
	void* handles [ 64 ] = { };
	int32_t started = 0;

	for ( int32_t i = 1; i < count; i++ ) {

		void* handle = platform::start_thread ( bc7_encode_worker, &job );

		if ( handle )
			handles [ started++ ] = handle;

	}

	bc7_encode_rows ( job );
	platform::join_threads ( handles, started );

}