#ifdef PLUMB_HARNESS

#include "render/video_tests/video_tests.h"
#include "base/math/math.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

void render::video_test_picture ( int32_t width, int32_t height, int32_t frame, bool noise, base::list < uint8_t >& bgra ) {

	int32_t side = base::min ( width, height ) / 3;
	int32_t square_x = ( frame * 3 ) % base::max ( 1, width - side );
	int32_t square_y = ( frame * 2 ) % base::max ( 1, height - side );

	bgra.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t* pixel = bgra.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 4;
			int32_t b = 96;
			int32_t g = 112;
			int32_t r = 128;

			if ( y >= height / 8 && y < height / 2 ) {

				int32_t wave = ( x * 2 + y + frame * 4 ) % 510;
				int32_t value = wave > 255 ? 510 - wave : wave;

				b = value;
				g = 255 - value / 2;
				r = 64 + value / 4;

			}

			int32_t u = x - square_x;
			int32_t v = y - square_y;

			if ( u >= 0 && v >= 0 && u < side && v < side ) {

				uint32_t hash = ( static_cast < uint32_t > ( u ) * 73856093u ) ^ ( static_cast < uint32_t > ( v ) * 19349663u );

				hash = ( hash ^ ( hash >> 13 ) ) * 0x5BD1E995u;

				int32_t grain = static_cast < int32_t > ( ( hash >> 24 ) % 41 ) - 20;
				int32_t tone = ( ( u / 6 + v / 6 ) & 1 ) ? 200 : 60;

				b = tone + grain;
				g = tone / 2 + 40 + grain;
				r = 255 - tone + grain;

			}

			if ( noise ) {

				uint32_t hash = ( static_cast < uint32_t > ( x ) * 2654435761u ) ^ ( static_cast < uint32_t > ( y ) * 40503u ) ^ ( static_cast < uint32_t > ( frame ) * 2246822519u );
				int32_t amount = ( ( x / 16 + y / 16 + frame ) % 5 ) * 30;

				hash = ( hash ^ ( hash >> 15 ) ) * 0x2C1B3C6Du;
				hash ^= hash >> 12;
				b = 128 + static_cast < int32_t > ( hash % static_cast < uint32_t > ( amount * 2 + 1 ) ) - amount;
				g = 128 + static_cast < int32_t > ( ( hash >> 8 ) % static_cast < uint32_t > ( amount * 2 + 1 ) ) - amount;
				r = 128 + static_cast < int32_t > ( ( hash >> 16 ) % static_cast < uint32_t > ( amount * 2 + 1 ) ) - amount;

			}

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( b, 0, 255 ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( g, 0, 255 ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( r, 0, 255 ) );
			pixel [ 3 ] = 255;

		}

	}

}

double render::video_test_psnr ( const uint8_t* a, const uint8_t* b, int32_t width, int32_t height, int32_t stride ) {

	uint64_t sum = 0;

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			int32_t difference = static_cast < int32_t > ( a [ y * stride + x ] ) - static_cast < int32_t > ( b [ y * stride + x ] );

			sum += static_cast < uint64_t > ( difference * difference );

		}

	}

	if ( sum == 0 )
		return 99.0;

	double error = static_cast < double > ( sum ) / ( static_cast < double > ( width ) * static_cast < double > ( height ) );

	return 10.0 * static_cast < double > ( math::log ( static_cast < float > ( 65025.0 / error ) ) ) / 2.302585093;

}

bool render::video_test_tables ( const h264_decoder& decoder, base::writer& notes ) {

	bool same = true;

	for ( int32_t column = 0; column < 5; column++ ) {

		const h264_code_set& set = decoder.tokens [ column ];
		int32_t listed = 0;

		for ( int32_t i = 0; i < ( column < 4 ? 68 : 20 ); i++ )
			listed += ( column < 4 ? h264_token_length [ column ] [ i ] : h264_dc_token_length [ i ] ) != 0 ? 1 : 0;

		if ( listed != set.count ) {

			notes.add ( L"video: coeff_token column " ).number ( column ).add ( L" has a different entry count\n" );
			same = false;

		}

		for ( int32_t i = 0; i < set.count; i++ ) {

			const h264_code& code = set.codes [ i ];
			int32_t at = code.first * 4 + code.second;
			int32_t length = column < 4 ? h264_token_length [ column ] [ at ] : h264_dc_token_length [ at ];
			uint32_t bits = column < 4 ? h264_token_code [ column ] [ at ] : h264_dc_token_code [ at ];

			if ( length != code.length || bits != code.bits ) {

				notes.add ( L"video: coeff_token column " ).number ( column ).add ( L" total " ).number ( code.first ).add ( L" ones " ).number ( code.second ).add ( L" differs\n" );
				same = false;

			}

		}

	}

	for ( int32_t total = 0; total < 15; total++ ) {

		for ( int32_t i = 0; i < decoder.zeros [ total ].count; i++ ) {

			const h264_code& code = decoder.zeros [ total ].codes [ i ];

			if ( h264_zeros_length [ total ] [ code.first ] != code.length || h264_zeros_code [ total ] [ code.first ] != code.bits ) {

				notes.add ( L"video: total_zeros " ).number ( total + 1 ).add ( L"/" ).number ( code.first ).add ( L" differs\n" );
				same = false;

			}

		}

	}

	for ( int32_t total = 0; total < 3; total++ ) {

		for ( int32_t i = 0; i < decoder.dc_zeros [ total ].count; i++ ) {

			const h264_code& code = decoder.dc_zeros [ total ].codes [ i ];

			if ( h264_dc_zeros_length [ total ] [ code.first ] != code.length || h264_dc_zeros_code [ total ] [ code.first ] != code.bits ) {

				notes.add ( L"video: chroma DC total_zeros " ).number ( total + 1 ).add ( L"/" ).number ( code.first ).add ( L" differs\n" );
				same = false;

			}

		}

	}

	for ( int32_t left = 0; left < 7; left++ ) {

		for ( int32_t i = 0; i < decoder.runs [ left ].count; i++ ) {

			const h264_code& code = decoder.runs [ left ].codes [ i ];

			if ( h264_run_length [ left ] [ code.first ] != code.length || h264_run_code [ left ] [ code.first ] != code.bits ) {

				notes.add ( L"video: run_before " ).number ( left + 1 ).add ( L"/" ).number ( code.first ).add ( L" differs\n" );
				same = false;

			}

		}

	}

	bool seen_intra [ 48 ] = { };
	bool seen_inter [ 48 ] = { };

	for ( int32_t i = 0; i < 48; i++ ) {

		seen_intra [ h264_spec_patterns [ i ] [ 0 ] ] = true;
		seen_inter [ h264_spec_patterns [ i ] [ 1 ] ] = true;

		if ( h264_inter_pattern [ i ] != h264_spec_patterns [ i ] [ 1 ] ) {

			notes.add ( L"video: inter coded_block_pattern " ).number ( i ).add ( L" differs\n" );
			same = false;

		}

	}

	for ( int32_t i = 0; i < 48; i++ )
		same = same && seen_intra [ i ] && seen_inter [ i ];

	for ( int32_t k = 0; k < 16; k++ )
		same = same && h264_zigzag [ k ] == h264_spec_scan [ k ] [ 1 ] * 4 + h264_spec_scan [ k ] [ 0 ];

	for ( int32_t m = 0; m < 6; m++ )
		for ( int32_t c = 0; c < 3; c++ )
			same = same && h264_rescale [ m ] [ c ] == h264_spec_norm [ m ] [ c ];

	for ( int32_t q = 0; q < 52; q++ )
		same = same && h264_chroma_qp [ q ] == ( q < 30 ? q : h264_spec_chroma_qp [ q - 30 ] );

	return same;

}

bool render::video_test_blocks ( h264_decoder& decoder, base::writer& notes ) {

	uint32_t seed = 2463534242u;

	auto next = [ & ] ( ) {

		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;

		return seed;

	};

	for ( int32_t trial = 0; trial < 6000; trial++ ) {

		int32_t kind = trial % 3;
		int32_t count = kind == 0 ? 4 : ( kind == 1 ? 15 : 16 );
		int32_t context = kind == 0 ? -1 : static_cast < int32_t > ( next ( ) % 17 );
		int32_t density = static_cast < int32_t > ( next ( ) % 17 );
		int32_t style = static_cast < int32_t > ( next ( ) % 4 );
		int32_t levels [ 16 ] = { };
		int32_t back [ 16 ] = { };

		for ( int32_t i = 0; i < count; i++ ) {

			if ( static_cast < int32_t > ( next ( ) % 16 ) >= density )
				continue;

			int32_t magnitude = style == 0 ? 1 : ( style == 1 ? 1 + static_cast < int32_t > ( next ( ) % 4 ) : ( style == 2 ? 1 + static_cast < int32_t > ( next ( ) % 60 ) : 1 + static_cast < int32_t > ( next ( ) % h264_level_limit ) ) );

			levels [ i ] = ( next ( ) & 1 ) ? -magnitude : magnitude;

		}

		bit_writer out;

		h264_write_block ( out, levels, count, context );

		int64_t length = static_cast < int64_t > ( out.bytes.count ( ) ) * 8 + out.used;

		bits_trailing ( out );

		h264_reader reader;
		int32_t total = 0;

		reader.data = out.bytes.data ( );
		reader.size = out.bytes.count ( );
		reader.limit = length;

		bool same = h264_decode_residual ( decoder, reader, context, 0, count, back, total ) && reader.position == length;

		for ( int32_t i = 0; same && i < count; i++ )
			same = levels [ i ] == back [ i ];

		if ( !same ) {

			notes.add ( L"video: CAVLC block " ).number ( trial ).add ( L" (count " ).number ( count ).add ( L", nC " ).number ( context ).add ( L") does not read back\n" );

			return false;

		}

	}

	return true;

}

void render::video_test_trial ( const video_trial& trial, const wchar_t* dump_folder, base::writer& sizes, video_outcome& outcome ) {

	video_writer video;
	base::list < uint8_t > pixels;
	base::list < char > dump;
	h264_decoder* decoder = new h264_decoder ( );
	bool picture = false;

	if ( !video_begin ( video, trial.width, trial.height, 30, trial.qp ) || !h264_decode_prepare ( *decoder ) ) {

		outcome.decoded = false;
		outcome.problem = L"the writer or decoder did not start";
		delete decoder;

		return;

	}

	video.lossless = trial.lossless;

	if ( !h264_decode_nal ( *decoder, video.sps.data ( ), video.sps.count ( ), picture ) || !h264_decode_nal ( *decoder, video.pps.data ( ), video.pps.count ( ), picture ) || decoder->crop_right != video.padded_width - trial.width || decoder->crop_bottom != video.padded_height - trial.height ) {

		outcome.decoded = false;
		outcome.problem = decoder->problem ? decoder->problem : L"the parameter sets read back wrong";
		delete decoder;

		return;

	}

	int32_t pw = video.padded_width;

	for ( int32_t frame = 0; frame < trial.frames; frame++ ) {

		video_test_picture ( trial.width, trial.height, frame, trial.noise, pixels );

		size_t before = video.media.size ( );

		video_frame ( video, pixels.data ( ) );

		const uint8_t* nal = video.media.data ( ) + before + 4;
		int32_t length = static_cast < int32_t > ( video.sizes.back ( ) ) - 4;

		if ( !h264_decode_nal ( *decoder, nal, length, picture ) || !picture ) {

			outcome.decoded = false;
			outcome.problem = decoder->problem ? decoder->problem : L"a picture did not decode";
			outcome.first_bad = frame;

			break;

		}

		bool key = ( nal [ 0 ] & 31 ) == 5;
		bool wanted = trial.lossless || frame % h264_key_interval == 0;

		outcome.keys += key ? 1 : 0;
		outcome.sync_right = outcome.sync_right && key == wanted;

		if ( key )
			outcome.key_bytes += video.sizes.back ( );
		else
			outcome.other_bytes += video.sizes.back ( );

		const base::list < uint8_t >& luma = trial.lossless ? video.luma : video.encoder.reference_luma;
		const base::list < uint8_t >& blue = trial.lossless ? video.blue : video.encoder.reference_blue;
		const base::list < uint8_t >& red = trial.lossless ? video.red : video.encoder.reference_red;
		bool same = luma.count ( ) == decoder->past_luma.count ( ) && blue.count ( ) == decoder->past_blue.count ( ) && red.count ( ) == decoder->past_red.count ( );

		for ( int32_t i = 0; same && i < luma.count ( ); i++ )
			same = luma.data ( ) [ i ] == decoder->past_luma.data ( ) [ i ];

		for ( int32_t i = 0; same && i < blue.count ( ); i++ )
			same = blue.data ( ) [ i ] == decoder->past_blue.data ( ) [ i ] && red.data ( ) [ i ] == decoder->past_red.data ( ) [ i ];

		if ( !same && outcome.exact ) {

			outcome.exact = false;
			outcome.first_bad = frame;

		}

		double luma_psnr = video_test_psnr ( decoder->past_luma.data ( ), video.luma.data ( ), trial.width, trial.height, pw );
		double blue_psnr = video_test_psnr ( decoder->past_blue.data ( ), video.blue.data ( ), trial.width / 2, trial.height / 2, pw / 2 );
		double red_psnr = video_test_psnr ( decoder->past_red.data ( ), video.red.data ( ), trial.width / 2, trial.height / 2, pw / 2 );

		outcome.luma_sum += luma_psnr;
		outcome.luma_low = base::min ( outcome.luma_low, luma_psnr );
		outcome.chroma_low = base::min ( outcome.chroma_low, base::min ( blue_psnr, red_psnr ) );
		sizes.number ( video.sizes.back ( ) ).add ( key ? L"* " : L" " );

		if ( dump_folder && frame < trial.dump_frames ) {

			for ( int32_t y = 0; y < trial.height; y++ )
				for ( int32_t x = 0; x < trial.width; x++ )
					dump.push ( static_cast < char > ( decoder->past_luma [ static_cast < size_t > ( y * pw + x ) ] ) );

			for ( int32_t plane = 0; plane < 2; plane++ )
				for ( int32_t y = 0; y < trial.height / 2; y++ )
					for ( int32_t x = 0; x < trial.width / 2; x++ )
						dump.push ( static_cast < char > ( ( plane ? decoder->past_red : decoder->past_blue ) [ static_cast < size_t > ( y * ( pw / 2 ) + x ) ] ) );

		}

	}

	outcome.sync_right = outcome.sync_right && video.sync.count ( ) == outcome.keys;

	for ( int32_t column = 0; column < 5; column++ )
		for ( int32_t i = 0; i < 68; i++ )
			outcome.token_uses [ column ] [ i ] = decoder->token_uses [ column ] [ i ];

	for ( int32_t i = 0; outcome.sync_right && i < video.sync.count ( ); i++ )
		outcome.sync_right = trial.lossless ? video.sync [ static_cast < size_t > ( i ) ] == static_cast < uint32_t > ( i + 1 ) : video.sync [ static_cast < size_t > ( i ) ] == static_cast < uint32_t > ( i * h264_key_interval + 1 );

	base::list < uint8_t > file;

	video_finish ( video, file );
	outcome.file_bytes = static_cast < uint64_t > ( file.count ( ) );

	if ( dump_folder ) {

		base::writer path;

		path.add ( dump_folder ).add ( L"/video_" ).add ( trial.name ).add ( L".mp4" );
		files::write ( path.text ( ), reinterpret_cast < const char* > ( file.data ( ) ), file.count ( ) );

		if ( !dump.empty ( ) ) {

			base::writer raw;

			raw.add ( dump_folder ).add ( L"/video_" ).add ( trial.name ).add ( L".yuv" );
			files::write ( raw.text ( ), dump.data ( ), dump.count ( ) );

		}

	}

	delete decoder;

}

int32_t render::video_self_test ( wchar_t* report, int32_t room, const wchar_t* dump_folder ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"video fail " ).add ( what ).add ( L"\n" );

	};

	h264_decoder* decoder = new h264_decoder ( );

	verify ( h264_decode_prepare ( *decoder ), L"the decoder's CAVLC tables typed from the spec are prefix-free and fit the code space" );
	verify ( video_test_tables ( *decoder, notes ), L"the encoder's CAVLC, pattern, scan and scale tables match the spec-typed ones" );
	verify ( decoder->ready && video_test_blocks ( *decoder, notes ), L"random CAVLC blocks, escapes included, read back exactly" );

	int32_t covered [ 5 ] [ 68 ] = { };

	video_trial trials [ 8 ];

	trials [ 0 ].width = 330;
	trials [ 0 ].height = 186;
	trials [ 0 ].frames = 181;
	trials [ 0 ].dump_frames = 181;
	trials [ 0 ].name = L"330x186";
	trials [ 1 ].width = 1280;
	trials [ 1 ].height = 720;
	trials [ 1 ].frames = 181;
	trials [ 1 ].dump_frames = 64;
	trials [ 1 ].name = L"1280x720";
	trials [ 2 ].width = 64;
	trials [ 2 ].height = 48;
	trials [ 2 ].frames = 8;
	trials [ 2 ].qp = 4;
	trials [ 2 ].dump_frames = 8;
	trials [ 2 ].name = L"qp4";
	trials [ 3 ].width = 64;
	trials [ 3 ].height = 48;
	trials [ 3 ].frames = 8;
	trials [ 3 ].qp = 51;
	trials [ 3 ].dump_frames = 8;
	trials [ 3 ].name = L"qp51";
	trials [ 4 ].width = 40;
	trials [ 4 ].height = 24;
	trials [ 4 ].frames = 3;
	trials [ 4 ].lossless = true;
	trials [ 4 ].dump_frames = 3;
	trials [ 4 ].name = L"pcm";
	trials [ 5 ].width = 160;
	trials [ 5 ].height = 96;
	trials [ 5 ].frames = 10;
	trials [ 5 ].qp = 0;
	trials [ 5 ].noise = true;
	trials [ 5 ].dump_frames = 10;
	trials [ 5 ].name = L"noise_qp0";
	trials [ 6 ].width = 160;
	trials [ 6 ].height = 96;
	trials [ 6 ].frames = 10;
	trials [ 6 ].qp = 14;
	trials [ 6 ].noise = true;
	trials [ 6 ].dump_frames = 10;
	trials [ 6 ].name = L"noise_qp14";
	trials [ 7 ].width = 160;
	trials [ 7 ].height = 96;
	trials [ 7 ].frames = 10;
	trials [ 7 ].qp = 30;
	trials [ 7 ].noise = true;
	trials [ 7 ].dump_frames = 10;
	trials [ 7 ].name = L"noise_qp30";

	base::list < wchar_t > detail;
	base::writer brief;

	auto keep = [ & ] ( const wchar_t* text ) {

		for ( const wchar_t* at = text; *at; at++ )
			detail.push ( *at );

	};

	brief.add ( L"video:" );

	for ( const video_trial& trial : trials ) {

		video_outcome outcome;
		base::writer sizes;
		base::writer summary;

		video_test_trial ( trial, dump_folder, sizes, outcome );

		for ( int32_t column = 0; column < 5; column++ )
			for ( int32_t i = 0; i < 68; i++ )
				covered [ column ] [ i ] += outcome.token_uses [ column ] [ i ];

		int32_t others = trial.frames - outcome.keys;
		double average = outcome.luma_sum / static_cast < double > ( base::max ( 1, trial.frames ) );
		int64_t key_average = static_cast < int64_t > ( outcome.key_bytes / static_cast < uint64_t > ( base::max ( 1, outcome.keys ) ) );
		int64_t other_average = static_cast < int64_t > ( outcome.other_bytes / static_cast < uint64_t > ( base::max ( 1, others ) ) );

		summary.add ( L"video " ).add ( trial.name ).add ( L" qp " ).number ( trial.qp ).add ( L": " ).number ( trial.frames ).add ( L" frames, " ).number ( outcome.keys ).add ( L" IDR, Y PSNR avg " ).fixed ( average, 2 ).add ( L" low " ).fixed ( outcome.luma_low, 2 ).add ( L", chroma low " ).fixed ( outcome.chroma_low, 2 );
		summary.add ( L", IDR avg " ).number ( key_average ).add ( L" B, P avg " ).number ( other_average ).add ( L" B, file " ).number ( static_cast < int64_t > ( outcome.file_bytes ) ).add ( L" B" );

		if ( outcome.problem )
			summary.add ( L", decoder: " ).add ( outcome.problem );

		if ( outcome.first_bad >= 0 )
			summary.add ( L", first bad frame " ).number ( outcome.first_bad );

		keep ( summary.text ( ) );
		keep ( L"\nsizes in bytes, * = IDR: " );
		keep ( sizes.text ( ) );
		keep ( L"\n" );

		if ( trial.qp == h264_default_qp && !trial.lossless )
			brief.add ( L" " ).add ( trial.name ).add ( L" Y " ).fixed ( average, 2 ).add ( L" dB IDR " ).number ( key_average ).add ( L" B P " ).number ( other_average ).add ( L" B;" );

		if ( !outcome.decoded || !outcome.exact )
			notes.add ( summary.text ( ) ).add ( L"\n" );

		verify ( outcome.decoded, L"every frame decodes with the independent decoder" );
		verify ( outcome.exact, L"the decoder output matches the encoder reconstruction bit for bit" );
		verify ( outcome.sync_right, L"IDR frames fall every 60 frames and stss lists exactly them" );

		if ( trial.lossless )
			verify ( outcome.luma_low == 99.0, L"I_PCM frames are lossless" );

		if ( trial.qp == h264_default_qp && !trial.lossless ) {

			verify ( average >= 38.0, L"luma PSNR averages at least 38 dB at QP 22" );
			verify ( outcome.keys == 4 && outcome.other_bytes / static_cast < uint64_t > ( base::max ( 1, others ) ) * 3 < outcome.key_bytes / 4, L"P frames cost under a third of an IDR frame" );

		}

	}

	int32_t reached = 0;
	int32_t entries = 0;

	keep ( L"coeff_token codes (nC column/TotalCoeff/TrailingOnes) never produced by these streams:" );

	for ( int32_t column = 0; column < 5; column++ ) {

		for ( int32_t i = 0; i < decoder->tokens [ column ].count; i++ ) {

			entries++;

			if ( covered [ column ] [ i ] > 0 ) {

				reached++;

				continue;

			}

			base::writer missing;

			missing.add ( L" " ).number ( column ).add ( L"/" ).number ( decoder->tokens [ column ].codes [ i ].first ).add ( L"/" ).number ( decoder->tokens [ column ].codes [ i ].second );
			keep ( missing.text ( ) );

		}

	}

	delete decoder;

	base::writer tally;

	tally.add ( L"\ncoeff_token codes produced: " ).number ( reached ).add ( L" of " ).number ( entries ).add ( L"\nvideo: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed\n" );
	keep ( tally.text ( ) );
	brief.add ( L" coeff_token " ).number ( reached ).add ( L"/" ).number ( entries ).add ( L"; " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );

	if ( dump_folder ) {

		base::list < char > bytes;
		base::writer path;

		for ( wchar_t value : detail )
			bytes.push ( static_cast < char > ( value < 128 ? value : '?' ) );

		path.add ( dump_folder ).add ( L"/video_report.txt" );
		files::write ( path.text ( ), bytes.data ( ), bytes.count ( ) );

	}

	base::writer line;

	line.add ( notes.text ( ) ).add ( brief.text ( ) );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}

#endif