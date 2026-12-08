#include "render/symbols/symbols.h"
#include "base/math/math.h"

void render::symbol_pen::polygon ( const float* points, int32_t count, bool hole ) {

	if ( count < 3 )
		return;

	float area = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t j = ( i + 1 ) % count;
		float xi = points [ i * 2 ];
		float yi = symbol_units - points [ i * 2 + 1 ];
		float xj = points [ j * 2 ];
		float yj = symbol_units - points [ j * 2 + 1 ];

		area += xi * yj - xj * yi;

	}

	bool reverse = hole ? area > 0.0f : area < 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {

		int32_t i = reverse ? count - 1 - k : k;
		outline_point& point = shape->points.emplace ( );

		point.x = points [ i * 2 ];
		point.y = symbol_units - points [ i * 2 + 1 ];
		point.on = true;

	}

	shape->ends.push ( shape->points.count ( ) - 1 );

}

void render::symbol_pen::dot ( float x, float y, float radius ) {

	float points [ 32 ];

	for ( int32_t i = 0; i < 16; i++ ) {

		float angle = static_cast < float > ( i ) * 6.2831853f / 16.0f;

		points [ i * 2 ] = x + math::cos ( angle ) * radius;
		points [ i * 2 + 1 ] = y + math::sin ( angle ) * radius;

	}

	polygon ( points, 16, false );

}

void render::symbol_pen::line ( float x0, float y0, float x1, float y1 ) {

	float dx = x1 - x0;
	float dy = y1 - y0;
	float length = math::sqrt ( dx * dx + dy * dy );

	if ( length > 0.001f ) {

		float nx = -dy / length * width * 0.5f;
		float ny = dx / length * width * 0.5f;
		float points [ 8 ] = { x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny };

		polygon ( points, 4, false );

	}

	dot ( x0, y0, width * 0.5f );
	dot ( x1, y1, width * 0.5f );

}

void render::symbol_pen::path ( const float* points, int32_t count, bool closed ) {

	for ( int32_t i = 0; i + 1 < count; i++ )
		line ( points [ i * 2 ], points [ i * 2 + 1 ], points [ i * 2 + 2 ], points [ i * 2 + 3 ] );

	if ( closed && count > 2 )
		line ( points [ ( count - 1 ) * 2 ], points [ ( count - 1 ) * 2 + 1 ], points [ 0 ], points [ 1 ] );

}

void render::symbol_pen::ring ( float x, float y, float radius ) {

	float outer [ 64 ];
	float inner [ 64 ];

	for ( int32_t i = 0; i < 32; i++ ) {

		float angle = static_cast < float > ( i ) * 6.2831853f / 32.0f;
		float c = math::cos ( angle );
		float s = math::sin ( angle );

		outer [ i * 2 ] = x + c * ( radius + width * 0.5f );
		outer [ i * 2 + 1 ] = y + s * ( radius + width * 0.5f );
		inner [ i * 2 ] = x + c * ( radius - width * 0.5f );
		inner [ i * 2 + 1 ] = y + s * ( radius - width * 0.5f );

	}

	polygon ( outer, 32, false );
	polygon ( inner, 32, true );

}

void render::symbol_pen::arc ( float x, float y, float radius, float from, float to ) {

	int32_t steps = 20;
	float px = x + math::cos ( from ) * radius;
	float py = y + math::sin ( from ) * radius;

	for ( int32_t i = 1; i <= steps; i++ ) {

		float angle = from + ( to - from ) * static_cast < float > ( i ) / static_cast < float > ( steps );
		float nx = x + math::cos ( angle ) * radius;
		float ny = y + math::sin ( angle ) * radius;

		line ( px, py, nx, ny );
		px = nx;
		py = ny;

	}

}

void render::symbol_pen::box ( float x0, float y0, float x1, float y1 ) {

	float points [ 8 ] = { x0, y0, x1, y0, x1, y1, x0, y1 };

	path ( points, 4, true );

}

bool render::symbol_outline ( uint32_t code, outline& out ) {

	out.points.clear ( );
	out.ends.clear ( );

	symbol_pen pen;

	pen.shape = &out;

	const float deg = 0.0174532925f;

	switch ( code ) {

		case 0xE700:
			pen.line ( 2.0f, 4.0f, 14.0f, 4.0f );
			pen.line ( 2.0f, 8.0f, 14.0f, 8.0f );
			pen.line ( 2.0f, 12.0f, 14.0f, 12.0f );
			break;

		case 0xE710:
			pen.line ( 8.0f, 2.5f, 8.0f, 13.5f );
			pen.line ( 2.5f, 8.0f, 13.5f, 8.0f );
			break;

		case 0xE738:
		case 0xE921:
			pen.line ( 3.0f, 8.0f, 13.0f, 8.0f );
			break;

		case 0xE711:
		case 0xE8BB:
			pen.line ( 3.5f, 3.5f, 12.5f, 12.5f );
			pen.line ( 12.5f, 3.5f, 3.5f, 12.5f );
			break;

		case 0xE712:
			pen.dot ( 3.0f, 8.0f, 1.2f );
			pen.dot ( 8.0f, 8.0f, 1.2f );
			pen.dot ( 13.0f, 8.0f, 1.2f );
			break;

		case 0xE713:
			pen.ring ( 8.0f, 8.0f, 2.2f );
			pen.ring ( 8.0f, 8.0f, 5.0f );

			for ( int32_t i = 0; i < 8; i++ ) {

				float a = static_cast < float > ( i ) * 45.0f * deg;

				pen.line ( 8.0f + math::cos ( a ) * 5.6f, 8.0f + math::sin ( a ) * 5.6f, 8.0f + math::cos ( a ) * 7.2f, 8.0f + math::sin ( a ) * 7.2f );

			}

			break;

		case 0xE71C: {

			float funnel [ 10 ] = { 2.0f, 3.0f, 14.0f, 3.0f, 9.5f, 8.5f, 9.5f, 13.5f, 6.5f, 12.0f };

			pen.path ( funnel, 5, false );
			pen.line ( 2.0f, 3.0f, 6.5f, 8.5f );
			pen.line ( 6.5f, 8.5f, 6.5f, 12.0f );
			break;

		}

		case 0xE721:
			pen.ring ( 6.5f, 6.5f, 4.5f );
			pen.line ( 10.0f, 10.0f, 14.0f, 14.0f );
			break;

		case 0xE72A:
			pen.line ( 2.0f, 8.0f, 14.0f, 8.0f );
			pen.line ( 9.0f, 3.0f, 14.0f, 8.0f );
			pen.line ( 9.0f, 13.0f, 14.0f, 8.0f );
			break;

		case 0xE72B:
			pen.line ( 2.0f, 8.0f, 14.0f, 8.0f );
			pen.line ( 7.0f, 3.0f, 2.0f, 8.0f );
			pen.line ( 7.0f, 13.0f, 2.0f, 8.0f );
			break;

		case 0xE72C:
			pen.arc ( 8.0f, 8.0f, 5.5f, 40.0f * deg, 320.0f * deg );
			pen.line ( 12.2f, 4.5f, 12.4f, 1.8f );
			pen.line ( 12.2f, 4.5f, 9.6f, 4.0f );
			break;

		case 0xE73E: {

			float tick [ 6 ] = { 2.5f, 8.5f, 6.0f, 12.0f, 13.5f, 4.0f };

			pen.path ( tick, 3, false );
			break;

		}

		case 0xE756: {

			float prompt [ 6 ] = { 4.0f, 6.0f, 6.5f, 8.0f, 4.0f, 10.0f };

			pen.box ( 1.5f, 2.5f, 14.5f, 13.5f );
			pen.path ( prompt, 3, false );
			pen.line ( 8.0f, 10.0f, 11.5f, 10.0f );
			break;

		}

		case 0xE76B: {

			float points [ 6 ] = { 10.5f, 3.0f, 5.5f, 8.0f, 10.5f, 13.0f };

			pen.path ( points, 3, false );
			break;

		}

		case 0xE76C: {

			float points [ 6 ] = { 5.5f, 3.0f, 10.5f, 8.0f, 5.5f, 13.0f };

			pen.path ( points, 3, false );
			break;

		}

		case 0xE70D: {

			float points [ 6 ] = { 3.0f, 5.5f, 8.0f, 10.5f, 13.0f, 5.5f };

			pen.path ( points, 3, false );
			break;

		}

		case 0xE70E: {

			float points [ 6 ] = { 3.0f, 10.5f, 8.0f, 5.5f, 13.0f, 10.5f };

			pen.path ( points, 3, false );
			break;

		}

		case 0xE793: {

			float half [ 40 ];

			pen.ring ( 8.0f, 8.0f, 6.0f );

			for ( int32_t i = 0; i < 20; i++ ) {

				float a = ( 90.0f + 180.0f * static_cast < float > ( i ) / 19.0f ) * deg;

				half [ i * 2 ] = 8.0f + math::cos ( a ) * 6.0f;
				half [ i * 2 + 1 ] = 8.0f + math::sin ( a ) * 6.0f;

			}

			pen.polygon ( half, 20, false );
			break;

		}

		case 0xE708: {

			float moon [ 80 ];

			for ( int32_t i = 0; i < 20; i++ ) {

				float a = ( 60.0f + 240.0f * static_cast < float > ( i ) / 19.0f ) * deg;

				moon [ i * 2 ] = 8.0f + math::cos ( a ) * 6.5f;
				moon [ i * 2 + 1 ] = 8.0f + math::sin ( a ) * 6.5f;

			}

			for ( int32_t i = 0; i < 20; i++ ) {

				float a = ( 300.0f - 240.0f * static_cast < float > ( i ) / 19.0f ) * deg;

				moon [ 40 + i * 2 ] = 11.0f + math::cos ( a ) * 4.6f;
				moon [ 40 + i * 2 + 1 ] = 5.5f + math::sin ( a ) * 4.6f;

			}

			pen.polygon ( moon, 40, false );
			break;

		}

		case 0xE706:
			pen.ring ( 8.0f, 8.0f, 3.0f );

			for ( int32_t i = 0; i < 8; i++ ) {

				float a = static_cast < float > ( i ) * 45.0f * deg;

				pen.line ( 8.0f + math::cos ( a ) * 5.3f, 8.0f + math::sin ( a ) * 5.3f, 8.0f + math::cos ( a ) * 7.0f, 8.0f + math::sin ( a ) * 7.0f );

			}

			break;

		case 0xE81C:
		case 0xE823: {

			float hands [ 6 ] = { 8.0f, 4.5f, 8.0f, 8.0f, 10.5f, 9.5f };

			pen.ring ( 8.0f, 8.0f, 6.2f );
			pen.path ( hands, 3, false );
			break;

		}

		case 0xE838:
		case 0xE8B7: {

			float folder [ 12 ] = { 1.5f, 3.5f, 6.0f, 3.5f, 7.5f, 5.0f, 14.5f, 5.0f, 14.5f, 13.0f, 1.5f, 13.0f };

			pen.path ( folder, 6, true );
			pen.line ( 1.5f, 7.0f, 14.5f, 7.0f );
			break;

		}

		case 0xE8A5:
		case 0xE8E5: {

			float page [ 10 ] = { 3.0f, 1.5f, 9.5f, 1.5f, 13.0f, 5.0f, 13.0f, 14.5f, 3.0f, 14.5f };
			float fold [ 6 ] = { 9.5f, 1.5f, 9.5f, 5.0f, 13.0f, 5.0f };

			pen.path ( page, 5, true );
			pen.path ( fold, 3, false );

			if ( code == 0xE8E5 ) {

				pen.line ( 8.0f, 7.0f, 8.0f, 12.0f );
				pen.line ( 5.8f, 9.5f, 8.0f, 7.0f );
				pen.line ( 10.2f, 9.5f, 8.0f, 7.0f );

			}

			break;

		}

		case 0xE8A9:
		case 0xE80A:
			pen.box ( 2.0f, 2.0f, 7.0f, 7.0f );
			pen.box ( 9.0f, 2.0f, 14.0f, 7.0f );
			pen.box ( 2.0f, 9.0f, 7.0f, 14.0f );
			pen.box ( 9.0f, 9.0f, 14.0f, 14.0f );
			break;

		case 0xE8C8:
		case 0xE923:
			pen.box ( 5.0f, 2.0f, 14.0f, 11.0f );
			pen.box ( 2.0f, 5.0f, 11.0f, 14.0f );
			break;

		case 0xE8D2:
			pen.line ( 3.0f, 14.0f, 8.0f, 2.0f );
			pen.line ( 8.0f, 2.0f, 13.0f, 14.0f );
			pen.line ( 5.0f, 10.0f, 11.0f, 10.0f );
			break;

		case 0xE8F1:
			pen.box ( 2.0f, 2.5f, 5.0f, 14.0f );
			pen.box ( 6.5f, 2.5f, 9.5f, 14.0f );
			pen.line ( 11.0f, 3.5f, 14.0f, 13.5f );
			break;

		case 0xE8FD:
			pen.dot ( 2.5f, 4.0f, 1.0f );
			pen.dot ( 2.5f, 8.0f, 1.0f );
			pen.dot ( 2.5f, 12.0f, 1.0f );
			pen.line ( 5.5f, 4.0f, 14.0f, 4.0f );
			pen.line ( 5.5f, 8.0f, 14.0f, 8.0f );
			pen.line ( 5.5f, 12.0f, 14.0f, 12.0f );
			break;

		case 0xE922:
			pen.box ( 3.0f, 3.0f, 13.0f, 13.0f );
			break;

		case 0xE943:
			{

				float left [ 6 ] = { 5.0f, 4.0f, 1.5f, 8.0f, 5.0f, 12.0f };
				float right [ 6 ] = { 11.0f, 4.0f, 14.5f, 8.0f, 11.0f, 12.0f };

				pen.path ( left, 3, false );
				pen.path ( right, 3, false );
				pen.line ( 9.5f, 2.5f, 6.5f, 13.5f );
				break;

			}

		case 0xE946:
			pen.ring ( 8.0f, 8.0f, 6.3f );
			pen.dot ( 8.0f, 5.0f, 0.9f );
			pen.line ( 8.0f, 7.5f, 8.0f, 11.5f );
			break;

		case 0xE9D9: {

			float pulse [ 12 ] = { 1.0f, 8.0f, 4.0f, 8.0f, 6.0f, 3.0f, 9.0f, 13.0f, 11.0f, 8.0f, 15.0f, 8.0f };

			pen.path ( pulse, 6, false );
			break;

		}

		case 0xE9F5:
		case 0xE950:
			pen.box ( 4.0f, 4.0f, 12.0f, 12.0f );

			for ( int32_t i = 0; i < 3; i++ ) {

				float at = 6.0f + static_cast < float > ( i ) * 2.0f;

				pen.line ( at, 1.5f, at, 4.0f );
				pen.line ( at, 12.0f, at, 14.5f );
				pen.line ( 1.5f, at, 4.0f, at );
				pen.line ( 12.0f, at, 14.5f, at );

			}

			break;

		case 0xE8A1:
			pen.box ( 2.0f, 2.0f, 14.0f, 14.0f );
			pen.line ( 4.5f, 5.5f, 11.5f, 5.5f );
			pen.line ( 4.5f, 8.5f, 11.5f, 8.5f );
			pen.line ( 4.5f, 11.5f, 9.0f, 11.5f );
			break;

		case 0xE81E: {

			float top [ 8 ] = { 8.0f, 2.0f, 14.0f, 5.5f, 8.0f, 9.0f, 2.0f, 5.5f };
			float under [ 6 ] = { 2.0f, 9.0f, 8.0f, 12.5f, 14.0f, 9.0f };

			pen.path ( top, 4, true );
			pen.path ( under, 3, false );
			break;

		}

		case 0xE896:
		case 0xE898: {

			float tray [ 8 ] = { 2.0f, 10.5f, 2.0f, 14.0f, 14.0f, 14.0f, 14.0f, 10.5f };

			pen.path ( tray, 4, false );
			pen.line ( 8.0f, 2.0f, 8.0f, 10.0f );

			if ( code == 0xE896 ) {

				pen.line ( 4.5f, 6.5f, 8.0f, 10.0f );
				pen.line ( 11.5f, 6.5f, 8.0f, 10.0f );

			} else {

				pen.line ( 4.5f, 5.5f, 8.0f, 2.0f );
				pen.line ( 11.5f, 5.5f, 8.0f, 2.0f );

			}

			break;

		}

		case 0xE945: {

			float bolt [ 14 ] = { 9.5f, 1.0f, 3.0f, 9.0f, 7.5f, 9.0f, 6.0f, 15.0f, 13.0f, 6.5f, 8.5f, 6.5f, 10.0f, 1.0f };

			pen.polygon ( bolt, 7, false );
			break;

		}

		case 0xE7BA: {

			float triangle [ 6 ] = { 8.0f, 2.0f, 14.5f, 13.5f, 1.5f, 13.5f };

			pen.path ( triangle, 3, true );
			pen.line ( 8.0f, 6.0f, 8.0f, 9.5f );
			pen.dot ( 8.0f, 11.6f, 0.9f );
			break;

		}

		case 0xE783:
			pen.ring ( 8.0f, 8.0f, 6.3f );
			pen.line ( 5.5f, 5.5f, 10.5f, 10.5f );
			pen.line ( 10.5f, 5.5f, 5.5f, 10.5f );
			break;

		case 0xE8D7:
			pen.ring ( 5.0f, 8.0f, 3.0f );
			pen.line ( 8.0f, 8.0f, 14.5f, 8.0f );
			pen.line ( 12.0f, 8.0f, 12.0f, 11.0f );
			pen.line ( 14.5f, 8.0f, 14.5f, 10.5f );
			break;

		case 0xE8EC: {

			float tag [ 10 ] = { 2.0f, 2.0f, 8.5f, 2.0f, 14.5f, 8.0f, 8.0f, 14.5f, 2.0f, 8.5f };

			pen.path ( tag, 5, true );
			pen.dot ( 5.2f, 5.2f, 1.0f );
			break;

		}

		case 0xEA86:
			pen.box ( 2.0f, 4.5f, 11.5f, 14.0f );
			pen.ring ( 6.75f, 3.0f, 1.5f );
			pen.ring ( 13.0f, 9.25f, 1.5f );
			break;

		case 0xE8CB: {

			float bend [ 6 ] = { 12.0f, 6.6f, 12.0f, 8.0f, 5.0f, 10.8f };

			pen.ring ( 4.0f, 3.0f, 1.6f );
			pen.ring ( 4.0f, 13.0f, 1.6f );
			pen.ring ( 12.0f, 5.0f, 1.6f );
			pen.line ( 4.0f, 4.6f, 4.0f, 11.4f );
			pen.path ( bend, 3, false );
			break;

		}

		case 0xE71B:
			pen.ring ( 5.0f, 11.0f, 3.0f );
			pen.ring ( 11.0f, 5.0f, 3.0f );
			pen.line ( 6.5f, 9.5f, 9.5f, 6.5f );
			break;

		case 0xE718: {

			float head [ 8 ] = { 5.0f, 2.0f, 11.0f, 2.0f, 10.0f, 8.5f, 6.0f, 8.5f };

			pen.path ( head, 4, true );
			pen.line ( 3.5f, 9.0f, 12.5f, 9.0f );
			pen.line ( 8.0f, 9.0f, 8.0f, 15.0f );
			break;

		}

		case 0xE70F: {

			float pencil [ 10 ] = { 2.0f, 14.0f, 3.0f, 10.5f, 11.0f, 2.5f, 13.5f, 5.0f, 5.5f, 13.0f };

			pen.path ( pencil, 5, true );
			pen.line ( 9.5f, 4.0f, 12.0f, 6.5f );
			break;

		}

		case 0xEC4A:
			pen.arc ( 8.0f, 9.5f, 6.0f, 150.0f * deg, 390.0f * deg );
			pen.line ( 8.0f, 9.5f, 11.0f, 5.5f );
			pen.dot ( 8.0f, 9.5f, 1.2f );
			break;

		case 0xE839:
			pen.box ( 6.0f, 1.5f, 10.0f, 5.5f );
			pen.box ( 1.5f, 10.5f, 5.5f, 14.5f );
			pen.box ( 10.5f, 10.5f, 14.5f, 14.5f );
			pen.line ( 8.0f, 5.5f, 8.0f, 8.0f );
			pen.line ( 3.5f, 8.0f, 12.5f, 8.0f );
			pen.line ( 3.5f, 8.0f, 3.5f, 10.5f );
			pen.line ( 12.5f, 8.0f, 12.5f, 10.5f );
			break;

		case 0xEB9F: {

			float hills [ 10 ] = { 1.5f, 12.0f, 6.0f, 7.5f, 9.0f, 10.5f, 11.0f, 8.5f, 14.5f, 12.0f };

			pen.box ( 1.5f, 2.5f, 14.5f, 13.5f );
			pen.path ( hills, 5, false );
			pen.dot ( 11.0f, 5.5f, 1.1f );
			break;

		}

		case 0xE767: {

			float speaker [ 12 ] = { 1.5f, 6.0f, 4.5f, 6.0f, 8.5f, 2.5f, 8.5f, 13.5f, 4.5f, 10.0f, 1.5f, 10.0f };

			pen.path ( speaker, 6, true );
			pen.arc ( 8.5f, 8.0f, 3.0f, -45.0f * deg, 45.0f * deg );
			pen.arc ( 8.5f, 8.0f, 5.5f, -45.0f * deg, 45.0f * deg );
			break;

		}

		case 0xE740: {

			float corners [ 4 ] [ 6 ] = { { 2.0f, 6.0f, 2.0f, 2.0f, 6.0f, 2.0f }, { 10.0f, 2.0f, 14.0f, 2.0f, 14.0f, 6.0f }, { 14.0f, 10.0f, 14.0f, 14.0f, 10.0f, 14.0f }, { 6.0f, 14.0f, 2.0f, 14.0f, 2.0f, 10.0f } };

			for ( int32_t i = 0; i < 4; i++ )
				pen.path ( corners [ i ], 3, false );

			break;

		}

		case 0xE73F: {

			float corners [ 4 ] [ 6 ] = { { 6.0f, 2.0f, 6.0f, 6.0f, 2.0f, 6.0f }, { 10.0f, 2.0f, 10.0f, 6.0f, 14.0f, 6.0f }, { 14.0f, 10.0f, 10.0f, 10.0f, 10.0f, 14.0f }, { 2.0f, 10.0f, 6.0f, 10.0f, 6.0f, 14.0f } };

			for ( int32_t i = 0; i < 4; i++ )
				pen.path ( corners [ i ], 3, false );

			break;

		}

		case 0xE7B8: {

			float lid [ 8 ] = { 2.0f, 5.5f, 4.0f, 2.0f, 12.0f, 2.0f, 14.0f, 5.5f };

			pen.box ( 2.0f, 5.5f, 14.0f, 14.0f );
			pen.path ( lid, 4, false );
			pen.line ( 8.0f, 2.0f, 8.0f, 5.5f );
			pen.line ( 6.0f, 8.5f, 10.0f, 8.5f );
			break;

		}

		case 0xE77B:
			pen.ring ( 8.0f, 5.0f, 3.0f );
			pen.arc ( 8.0f, 15.0f, 6.0f, 195.0f * deg, 345.0f * deg );
			break;

		case 0xE768: {

			float triangle [ 6 ] = { 4.0f, 2.5f, 13.0f, 8.0f, 4.0f, 13.5f };

			pen.path ( triangle, 3, true );
			break;

		}

		case 0xE769:
			pen.line ( 5.0f, 3.0f, 5.0f, 13.0f );
			pen.line ( 11.0f, 3.0f, 11.0f, 13.0f );
			break;

		case 0xE751: {

			float head [ 6 ] = { 9.0f, 10.5f, 7.0f, 12.5f, 9.0f, 14.5f };

			pen.line ( 2.0f, 3.5f, 14.0f, 3.5f );
			pen.line ( 2.0f, 8.0f, 11.5f, 8.0f );
			pen.arc ( 11.5f, 10.25f, 2.25f, 270.0f * deg, 450.0f * deg );
			pen.line ( 11.5f, 12.5f, 7.0f, 12.5f );
			pen.path ( head, 3, false );
			pen.line ( 2.0f, 12.5f, 4.5f, 12.5f );
			break;

		}

		case 0xE709: {

			float plane [ 8 ] = { 1.5f, 8.0f, 14.5f, 2.0f, 10.0f, 14.5f, 7.5f, 9.0f };

			pen.path ( plane, 4, true );
			pen.line ( 7.5f, 9.0f, 14.5f, 2.0f );
			break;

		}

		case 0xE7A7: {

			float head [ 6 ] = { 5.0f, 3.0f, 2.0f, 6.0f, 5.0f, 9.0f };

			pen.line ( 2.0f, 6.0f, 10.0f, 6.0f );
			pen.arc ( 10.0f, 10.0f, 4.0f, 270.0f * deg, 450.0f * deg );
			pen.line ( 10.0f, 14.0f, 6.0f, 14.0f );
			pen.path ( head, 3, false );
			break;

		}

		case 0xE7A6: {

			float head [ 6 ] = { 11.0f, 3.0f, 14.0f, 6.0f, 11.0f, 9.0f };

			pen.line ( 14.0f, 6.0f, 6.0f, 6.0f );
			pen.arc ( 6.0f, 10.0f, 4.0f, 270.0f * deg, 90.0f * deg );
			pen.line ( 6.0f, 14.0f, 10.0f, 14.0f );
			pen.path ( head, 3, false );
			break;

		}

		case 0xE734: {

			float star [ 20 ];

			for ( int32_t i = 0; i < 10; i++ ) {

				float a = ( -90.0f + 36.0f * static_cast < float > ( i ) ) * deg;
				float r = ( i & 1 ) ? 2.8f : 6.5f;

				star [ i * 2 ] = 8.0f + math::cos ( a ) * r;
				star [ i * 2 + 1 ] = 8.5f + math::sin ( a ) * r;

			}

			pen.path ( star, 10, true );
			break;

		}

		case 0xE71A:
			pen.box ( 3.5f, 3.5f, 12.5f, 12.5f );
			break;

		case 0xEA18: {

			float shield [ 12 ] = { 8.0f, 1.5f, 14.0f, 3.5f, 13.0f, 9.0f, 8.0f, 14.5f, 3.0f, 9.0f, 2.0f, 3.5f };

			pen.path ( shield, 6, true );
			break;

		}

		case 0xE916:
			pen.ring ( 8.0f, 9.0f, 5.5f );
			pen.line ( 8.0f, 9.0f, 8.0f, 6.0f );
			pen.line ( 6.0f, 1.5f, 10.0f, 1.5f );
			pen.line ( 8.0f, 1.5f, 8.0f, 3.5f );
			pen.line ( 12.3f, 4.4f, 13.5f, 3.2f );
			break;

		case 0xE707:
		case 0xE81D:
			pen.ring ( 8.0f, 6.0f, 2.0f );
			pen.arc ( 8.0f, 6.0f, 5.0f, 150.0f * deg, 390.0f * deg );
			pen.line ( 8.0f + math::cos ( 150.0f * deg ) * 5.0f, 6.0f + math::sin ( 150.0f * deg ) * 5.0f, 8.0f, 15.0f );
			pen.line ( 8.0f + math::cos ( 30.0f * deg ) * 5.0f, 6.0f + math::sin ( 30.0f * deg ) * 5.0f, 8.0f, 15.0f );
			break;

		case 0xE8A3:
			pen.ring ( 6.5f, 6.5f, 4.5f );
			pen.line ( 10.0f, 10.0f, 14.0f, 14.0f );
			pen.line ( 4.5f, 6.5f, 8.5f, 6.5f );
			pen.line ( 6.5f, 4.5f, 6.5f, 8.5f );
			break;

		case 0xE790:
			pen.ring ( 8.0f, 8.0f, 6.3f );
			pen.dot ( 5.0f, 6.5f, 1.1f );
			pen.dot ( 8.0f, 4.5f, 1.1f );
			pen.dot ( 11.0f, 6.5f, 1.1f );
			pen.dot ( 6.0f, 10.5f, 1.1f );
			break;

		case 0xE7AD: {

			float head [ 6 ] = { 6.8f, 0.6f, 9.0f, 2.5f, 6.8f, 4.4f };

			pen.arc ( 8.0f, 8.0f, 5.5f, 0.0f, 270.0f * deg );
			pen.path ( head, 3, false );
			break;

		}

		case 0xE714: {

			float lens [ 8 ] = { 10.5f, 7.0f, 14.5f, 4.5f, 14.5f, 11.5f, 10.5f, 9.0f };

			pen.box ( 1.5f, 4.0f, 10.5f, 12.0f );
			pen.path ( lens, 4, true );
			break;

		}

		case 0xE72E:
			pen.box ( 3.0f, 7.0f, 13.0f, 14.5f );
			pen.arc ( 8.0f, 7.0f, 3.5f, 180.0f * deg, 360.0f * deg );
			pen.dot ( 8.0f, 10.75f, 1.0f );
			break;

		case 0xE8AB: {

			float right [ 6 ] = { 10.0f, 2.0f, 13.0f, 5.0f, 10.0f, 8.0f };
			float left [ 6 ] = { 6.0f, 8.0f, 3.0f, 11.0f, 6.0f, 14.0f };

			pen.line ( 2.0f, 5.0f, 13.0f, 5.0f );
			pen.path ( right, 3, false );
			pen.line ( 14.0f, 11.0f, 3.0f, 11.0f );
			pen.path ( left, 3, false );
			break;

		}

		case 0xE890: {

			float eye [ 40 ];

			for ( int32_t i = 0; i < 10; i++ ) {

				float t = static_cast < float > ( i ) / 9.0f;
				float top = ( 208.0f + 124.0f * t ) * deg;
				float bottom = ( 28.0f + 124.0f * t ) * deg;

				eye [ i * 2 ] = 8.0f + math::cos ( top ) * 8.5f;
				eye [ i * 2 + 1 ] = 12.0f + math::sin ( top ) * 8.5f;
				eye [ 20 + i * 2 ] = 8.0f + math::cos ( bottom ) * 8.5f;
				eye [ 20 + i * 2 + 1 ] = 4.0f + math::sin ( bottom ) * 8.5f;

			}

			pen.path ( eye, 20, true );
			pen.ring ( 8.0f, 8.0f, 2.2f );
			break;

		}

		case 0xE74A: {

			float head [ 6 ] = { 3.0f, 7.0f, 8.0f, 2.0f, 13.0f, 7.0f };

			pen.line ( 8.0f, 14.0f, 8.0f, 2.0f );
			pen.path ( head, 3, false );
			break;

		}

		default:
			return false;

	}

	return !out.points.empty ( );

}