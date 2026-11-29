//===========================================================================
// The host's ways: what Resolume does that a clean offline loop does not --
// draw each instant more than once, send milliseconds, hand over a frame of
// no length, leave its own GL state bound, live in a $HOME with a quote in
// it, and hand an effect a keyed clip. Included into checks.inc after
// physics.inc.
//===========================================================================

/// Pixels of two outputs of the same instant that differ: to the bit on a
/// GPU, whose draws are exact. On Apple's software renderer two rigs drawing
/// the same instant once each already differ by a float ULP or two (2.4e-7
/// seen), so there it is by more than 1e-5 -- forty times that noise, and far
/// under what a repeat that steps anything changes (0.1 and up).
int differingPixels( const Floats& a, const Floats& b )
{
	if( a.size() != b.size() )
		return -1;
	const double tolerance = g_software ? 1e-5 : 0.0;
	int n = 0;
	for( size_t i = 0; i < a.size(); i += 4 )
	{
		if( tolerance == 0.0 )
		{
			n += std::memcmp( &a[ i ], &b[ i ], 4 * sizeof( float ) ) != 0;
			continue;
		}
		double d = 0.0;
		for( size_t c = 0; c < 4; ++c )
			d = std::max( d, static_cast< double >( std::fabs( a[ i + c ] - b[ i + c ] ) ) );
		n += d > tolerance;
	}
	return n;
}

//===========================================================================
// --instant: drawn three times at each host time, every draw is the instant
// drawn once, to the bit, and nothing runs three times fast.
//===========================================================================
int runInstant( const Perturb& perturb )
{
	std::printf( "\n=== instant: drawn three times at each host time (Resolume's preview, output and thumbnails), every draw is the "
	             "instant drawn once, to the bit, and nothing runs three times fast\n" );
	struct Scenario
	{
		const char* name;
		std::function< void( Rig& ) > set;
		bool kicks;///< the harness's music in the Audio buffer
		bool fires;///< Fire pressed every 20 frames
	};
	const Scenario scenarios[] = {
		{ "the defaults (a beat-locked disc in 8% room light)", []( Rig& ) {}, false, false },
		{ "Persistence 100 ms under a 30 Hz strobe", []( Rig& r ) {
			 r.Set( PT_TRIGGER, static_cast< float >( Trigger::Rate ) );
			 r.Set( PT_RATE, ParamFromRate( 30.0 ) );
			 r.Set( PT_PERSISTENCE, ParamFromPersistence( 0.1 ) );
		 },
		  false, false },
		{ "a hand-spun disc pushed by the onsets in the harness's music", []( Rig& r ) {
			 r.Set( PT_TRIGGER, static_cast< float >( Trigger::Onset ) );
			 r.Set( PT_DRIVE, static_cast< float >( Drive::Hand ) );
		 },
		  true, false },
		{ "Fire Only on a hand-spun disc, Fire pressed every 20 frames", []( Rig& r ) {
			 r.Set( PT_TRIGGER, static_cast< float >( Trigger::FireOnly ) );
			 r.Set( PT_DRIVE, static_cast< float >( Drive::Hand ) );
		 },
		  false, true },
		{ "Rate 157 Hz through a 200-degree shutter, 300 RPM", []( Rig& r ) {
			 r.Set( PT_TRIGGER, static_cast< float >( Trigger::Rate ) );
			 r.Set( PT_RATE, ParamFromRate( 157.0 ) );
			 r.Set( PT_SHUTTER, ParamFromShutter( 200.0 / 360.0 ) );
			 r.Set( PT_SYNC, 0.0f );
			 r.Set( PT_RPM, ParamFromMotor( 300.0 * kRpm ) );
		 },
		  false, false },
		{ "the drum with Persistence 100 ms", []( Rig& r ) {
			 r.Set( PT_VIEW, static_cast< float >( View::Drum ) );
			 r.Set( PT_PERSISTENCE, ParamFromPersistence( 0.1 ) );
		 },
		  false, false },
	};
	constexpr int kFrames = 90;
	for( const Raster& raster : kRasters )
		for( const Scenario& s : scenarios )
		{
			Rig once, thrice;
			once.repeat   = 1;
			thrice.repeat = 3;
			for( Rig* rig : { &once, &thrice } )
			{
				if( !rig->Init( raster.w, raster.h ) )
					return 1;
				hook( *rig, perturb );
				s.set( *rig );
				rig->beforeFrame = [ rig, &s ]( int f ) {
					if( s.kicks )
						feedKicks( rig->plugin, f );
					if( s.fires )
						rig->Set( PT_FIRE, f % 20 == 5 ? 1.0f : 0.0f );
				};
			}
			int differ = 0, worstPixels = 0;
			for( int f = 0; f < kFrames; ++f )
			{
				if( !once.Render( 1 ) || !thrice.Render( 1 ) )
					return 1;
				const int pixels = differingPixels( once.Output(), thrice.Output() );
				differ += pixels != 0;
				worstPixels = std::max( worstPixels, pixels );
			}
			const ZoetropePlugin &a = once.plugin, &b = thrice.plugin;
			const bool sameState = a.FrameCount() == b.FrameCount() && a.StrobeState().Fired() == b.StrobeState().Fired()
			                       && a.DiscState().Angle() == b.DiscState().Angle()
			                       && a.CardState().FrameOf( 0 ) == b.CardState().FrameOf( 0 );
			Check( differ == 0 && sameState && a.RepeatCount() == 0 && b.RepeatCount() == 2 * kFrames,
			       fmt( "%dx%d, %s: %d of %d instants drawn differently (worst %d pixels); frames counted %lld / %lld, flashes %llu / "
			            "%llu, the disc at %.9f / %.9f rad, %lld draws taken as repeats (want %d)",
			            raster.w, raster.h, s.name, differ, kFrames, worstPixels, a.FrameCount(), b.FrameCount(), a.StrobeState().Fired(),
			            b.StrobeState().Fired(), a.DiscState().Angle(), b.DiscState().Angle(), b.RepeatCount(), 2 * kFrames ) );
		}

	//A control moved between two draws of one instant (a fader, or the
	//demo's paused clock) shows on the second draw as if it had been there
	//for the first -- with Persistence too, where a repeat must fold the
	//instant again rather than show the afterimage it already has.
	constexpr int kMoved = 45;
	for( const Raster& raster : kRasters )
		for( int persistence : { 0, 1 } )
		{
			Rig before, between;
			before.repeat  = 1;
			between.repeat = 2;
			for( Rig* rig : { &before, &between } )
			{
				if( !rig->Init( raster.w, raster.h ) )
					return 1;
				hook( *rig, perturb );
				rig->Set( PT_TRIGGER, static_cast< float >( Trigger::Rate ) );
				rig->Set( PT_RATE, ParamFromRate( 30.0 ) );
				rig->Set( PT_PERSISTENCE, persistence ? ParamFromPersistence( 0.1 ) : 0.0f );
			}
			before.beforeFrame = [ &before ]( int f ) {
				if( f == kMoved )
					before.Set( PT_ROOM_LIGHT, 0.5f );
			};
			between.beforeDraw = [ &between ]( int f, int draw ) {
				if( f == kMoved && draw == 1 )
					between.Set( PT_ROOM_LIGHT, 0.5f );
			};
			int differ = 0, firstAt = -1;
			for( int f = 0; f < 60; ++f )
			{
				if( !before.Render( 1 ) || !between.Render( 1 ) )
					return 1;
				if( differingPixels( before.Output(), between.Output() ) != 0 )
				{
					differ += 1;
					if( firstAt < 0 )
						firstAt = f;
				}
			}
			Check( differ == 0, fmt( "%dx%d, Persistence %s, Room Light 0.08 to 0.5 between the two draws of frame %d: %d of 60 frames "
			                         "differ from Room Light moved before the frame%s",
			                         raster.w, raster.h, persistence ? "100 ms" : "off", kMoved, differ,
			                         differ ? fmt( " (the first, frame %d)", firstAt ).c_str() : "" ) );
		}
	return Verdict();
}

//===========================================================================
// --clock: Resolume's milliseconds, an hour in. The unit is voted
// milliseconds against the wall; the frame it is settled on steps by one host
// frame, so the disc neither stops nor leaps, a Sync disc stays locked and no
// beat's flash is lost; and draws repeated during the vote change nothing.
//===========================================================================
int runClock( const Perturb& perturb )
{
	std::printf( "\n=== clock: SetTime in milliseconds an hour in, as Resolume sends it: voted milliseconds; the frame the vote settles "
	             "on steps one frame (the disc neither stops nor leaps, a Sync disc stays locked, no flash is lost); repeats in the "
	             "vote change nothing\n" );
	const Raster raster  = kRasters.back();
	constexpr int kFrames = 40;
	struct Run
	{
		std::vector< double > advance;///< per frame from the second, rad
		std::vector< double > lock;   ///< the disc's angle at each flash, modulo a station
		std::vector< Floats > pictures;
		double omega      = 0.0;
		long long flashes = 0;
		int settled       = -1;
		double scale      = 0.0;
	};
	const double motorRpm = 30.0;
	auto run = [ & ]( bool sync, int repeat, Run& out ) -> bool {
		Rig rig;
		rig.bpm = 240.0;
		if( !startRig( rig, raster, lookClip, perturb ) )
			return false;
		rig.Set( PT_ROOM_LIGHT, 0.3f );
		if( sync )
		{
			rig.Set( PT_TRIGGER, static_cast< float >( Trigger::EighthBeat ) );
			rig.Set( PT_SYNC, 1.0f );
			rig.Set( PT_SLIP, ParamFromSlip( 1.0 ) );
		}
		else
			rig.Set( PT_RPM, ParamFromMotor( motorRpm * kRpm ) );
		//Undo the unit the harness declares: the plugin votes, as in Resolume.
		rig.plugin.SetClockScaleForTest( 0.0 );
		rig.timeScale  = 1000.0;
		rig.timeOrigin = 3600.0;
		rig.repeat     = repeat;
		//The wall at 60 fps, and a millisecond on between an instant's draws.
		rig.beforeDraw = [ &rig ]( int f, int draw ) { rig.plugin.SetWallClockForTest( 50.0 + f / rig.fps + draw * 1e-3 ); };
		const double pitch = kTwoPi / StationsFromParam( 8.0f );
		double last        = 0.0;
		for( int f = 0; f < kFrames; ++f )
		{
			const unsigned long long before = rig.plugin.StrobeState().Fired();
			if( !rig.Render( 1 ) )
				return false;
			const Disc& disc   = rig.plugin.DiscState();
			const double angle = disc.Angle();
			if( f > 0 )
				out.advance.push_back( wrapTo( angle - last, kTwoPi ) );
			last = angle;
			const unsigned long long fired = rig.plugin.StrobeState().Fired() - before;
			out.flashes += static_cast< long long >( fired );
			const auto& flashes = rig.plugin.StrobeState().Flashes();
			const double start  = rig.plugin.Now() - disc.FrameLength();
			for( size_t k = flashes.size() - std::min< size_t >( fired, flashes.size() ); k < flashes.size(); ++k )
				out.lock.push_back( Reduce( disc.StartAngle() + disc.AdvanceAt( flashes[ k ].start - start ) ) );
			if( out.settled < 0 && rig.plugin.ClockScale() != 0.0 )
				out.settled = f;
			out.pictures.push_back( rig.Output() );
		}
		out.scale = rig.plugin.ClockScale();
		out.omega = rig.plugin.DiscState().Omega();
		const double first = out.lock.empty() ? 0.0 : out.lock.front();
		for( double& a : out.lock )
			a = wrapTo( a - first, pitch );
		return true;
	};
	Run motorOnce, motorThrice, syncOnce, syncThrice;
	if( !run( false, 1, motorOnce ) || !run( false, 3, motorThrice ) || !run( true, 1, syncOnce ) || !run( true, 3, syncThrice ) )
		return 1;

	Check( motorOnce.scale == 0.001 && motorOnce.settled >= 0 && motorOnce.settled <= 6,
	       fmt( "the unit: %g (want 0.001, milliseconds), settled on frame %d (want by frame 6)", motorOnce.scale, motorOnce.settled ) );

	for( const Run* r : { &motorOnce, &motorThrice } )
	{
		//The motor's own speed (RPM's control is a float), a 60th of a second.
		const double step = r->omega / 60.0;
		double worst = 0.0;
		int worstAt  = 0;
		for( size_t k = 0; k < r->advance.size(); ++k )
			if( std::fabs( r->advance[ k ] - step ) > worst )
			{
				worst   = std::fabs( r->advance[ k ] - step );
				worstAt = static_cast< int >( k ) + 1;
			}
		Check( worst < 1e-9, fmt( "Motor at %.0f RPM, %s: every frame turns the disc %.6f rad, the frame the vote settled on (%d) "
		                          "included: worst departure %.2e rad on frame %d (tolerance 1e-9)",
		                          motorRpm, r == &motorOnce ? "drawn once" : "drawn three times", step, r->settled, worst, worstAt ) );
	}

	//Eighth Beat at 240 BPM: a flash every 1/32 s, so 20 boundaries in the
	//39 frames after the first.
	const long long wantFlashes = 20;
	for( const Run* r : { &syncOnce, &syncThrice } )
	{
		double spread = 0.0;
		for( double a : r->lock )
			spread = std::max( spread, std::fabs( a ) );
		Check( r->flashes == wantFlashes && spread < 1e-5,
		       fmt( "Sync, Slip 1, Eighth Beat at 240 BPM, %s: %lld flashes (want %lld), the disc at every flash within %.2e rad "
		            "of the first's place, modulo a station (tolerance 1e-5): locked across the switch on frame %d",
		            r == &syncOnce ? "drawn once" : "drawn three times", r->flashes, wantFlashes, spread, r->settled ) );
	}

	for( const auto& pair : { std::make_pair( &motorOnce, &motorThrice ), std::make_pair( &syncOnce, &syncThrice ) } )
	{
		int differ = 0, firstAt = -1;
		for( size_t f = 0; f < pair.first->pictures.size(); ++f )
			if( differingPixels( pair.first->pictures[ f ], pair.second->pictures[ f ] ) != 0 )
			{
				differ += 1;
				if( firstAt < 0 )
					firstAt = static_cast< int >( f );
			}
		Check( differ == 0, fmt( "%s, each instant drawn three times a millisecond apart on the wall: %d of %d instants drawn "
		                         "differently from once%s, before the vote settles and after",
		                         pair.first == &motorOnce ? "Motor" : "Sync", differ, kFrames,
		                         differ ? fmt( " (the first on frame %d)", firstAt ).c_str() : "" ) );
	}
	return Verdict();
}

//===========================================================================
// --follower (no GL): a frame of no length moves nothing in the onset
// detector. Each frame followed by an update with no time and the same
// spectrum (a repeat past the guard, a stopped or backward host clock) must
// fire on the same frames and keep the same level and kick.
//===========================================================================
int runFollower( const Perturb& )
{
	std::printf( "\n=== follower: a frame of no length moves nothing in the onset detector (its floor, its peak and its kick stay put; "
	             "only the first frame snaps)\n" );
	audio::Settings settings;
	settings.sensitivity = static_cast< float >( SensitivityFromThreshold( 0.4f ) );
	audio::Analyser once, twice;
	std::vector< int > kicks, onceAt, twiceAt;
	double worstLevel = 0.0, worstKick = 0.0;
	float bins[ audio::kBins ];
	for( int f = 0; f < 600; ++f )
	{
		//A quiet hi-hat bed that changes every frame, and a kick every half
		//second from frame 20, soft and hard by turns.
		const int since = ( f - 20 ) % 30;
		const bool hard = ( ( f - 20 ) / 30 ) % 2 == 1;
		if( f >= 20 && since == 0 )
			kicks.push_back( f );
		for( int bin = 0; bin < audio::kBins; ++bin )
		{
			double v = bin > 40 ? 0.05 + 0.02 * hash01( static_cast< uint32_t >( f ), static_cast< uint32_t >( bin ) ) : 0.02;
			if( f >= 20 && since < 4 && bin < 10 )
				v += ( hard ? 0.9 : 0.25 ) * std::exp( -since * 0.8 );
			bins[ bin ] = static_cast< float >( v );
		}
		const unsigned long long a0 = once.Onsets(), b0 = twice.Onsets();
		once.Update( bins, audio::kBins, 1.0f / 60.0f, settings );
		twice.Update( bins, audio::kBins, 1.0f / 60.0f, settings );
		twice.Update( bins, audio::kBins, 0.0f, settings );
		if( once.Onsets() > a0 )
			onceAt.push_back( f );
		if( twice.Onsets() > b0 )
			twiceAt.push_back( f );
		worstLevel = std::max( worstLevel, static_cast< double >( std::fabs( once.Level() - twice.Level() ) ) );
		worstKick  = std::max( worstKick, static_cast< double >( std::fabs( once.Kick() - twice.Kick() ) ) );
	}
	Check( onceAt == kicks, fmt( "once a frame: %zu onsets for %zu kicks, %s", onceAt.size(), kicks.size(),
	                             onceAt == kicks ? "each on its kick's frame" : "NOT on the kicks' frames" ) );
	Check( twiceAt == onceAt && worstLevel == 0.0 && worstKick == 0.0,
	       fmt( "each frame and then a frame of no length: %zu onsets (once a frame: %zu), the level out by %.3g at worst and the "
	            "kick by %.3g (want the same onsets, and 0)",
	            twiceAt.size(), onceAt.size(), worstLevel, worstKick ) );
	return Verdict();
}

//===========================================================================
// --glstate: the host's GL state, all of it dirtied, comes back as it was
// from InitGL, ProcessOpenGL and DeInitGL, and none of it reaches the
// picture.
//===========================================================================
namespace
{
GLuint compileHostProgram()
{
	const char* vs = "#version 410 core\nlayout( location = 0 ) in vec4 p;\nvoid main() { gl_Position = p; }\n";
	const char* fs = "#version 410 core\nout vec4 c;\nvoid main() { c = vec4( 1.0 ); }\n";
	GLuint v = glCreateShader( GL_VERTEX_SHADER ), f = glCreateShader( GL_FRAGMENT_SHADER );
	glShaderSource( v, 1, &vs, nullptr );
	glShaderSource( f, 1, &fs, nullptr );
	glCompileShader( v );
	glCompileShader( f );
	GLuint program = glCreateProgram();
	glAttachShader( program, v );
	glAttachShader( program, f );
	glLinkProgram( program );
	glDeleteShader( v );
	glDeleteShader( f );
	GLint linked = 0;
	glGetProgramiv( program, GL_LINK_STATUS, &linked );
	return linked ? program : 0;
}

/// A host's GL state, every piece of it something other than the default.
struct DirtyHost
{
	static constexpr int kUnits = 4;
	GLuint program = 0, vao = 0, vbo = 0, readFBO = 0, readTexture = 0, packBuffer = 0, unpackBuffer = 0;
	GLuint tex2D[ kUnits ] = {}, texArray[ kUnits ] = {};
	GLuint drawFBO = 0;
	int w = 0, h = 0;

	bool Create( GLuint hostFBO, int width, int height )
	{
		drawFBO = hostFBO;
		w       = width;
		h       = height;
		program = compileHostProgram();
		glGenVertexArrays( 1, &vao );
		glGenBuffers( 1, &vbo );
		glBindBuffer( GL_ARRAY_BUFFER, vbo );
		glBufferData( GL_ARRAY_BUFFER, 64, nullptr, GL_STATIC_DRAW );
		glBindBuffer( GL_ARRAY_BUFFER, 0 );
		//A pixel unpack buffer far too short for any allocation: a glTexImage
		//with a null pointer reads from it rather than allocating.
		glGenBuffers( 1, &packBuffer );
		glGenBuffers( 1, &unpackBuffer );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, packBuffer );
		glBufferData( GL_PIXEL_PACK_BUFFER, 16, nullptr, GL_STREAM_READ );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, 0 );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, unpackBuffer );
		glBufferData( GL_PIXEL_UNPACK_BUFFER, 16, nullptr, GL_STREAM_DRAW );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		const float texel[ 4 ] = { 0.1f, 0.2f, 0.3f, 0.4f };
		glGenTextures( kUnits, tex2D );
		glGenTextures( kUnits, texArray );
		for( int u = 0; u < kUnits; ++u )
		{
			glBindTexture( GL_TEXTURE_2D, tex2D[ u ] );
			glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA32F, 1, 1, 0, GL_RGBA, GL_FLOAT, texel );
			glBindTexture( GL_TEXTURE_2D_ARRAY, texArray[ u ] );
			glTexImage3D( GL_TEXTURE_2D_ARRAY, 0, GL_RGBA32F, 1, 1, 1, 0, GL_RGBA, GL_FLOAT, texel );
		}
		glBindTexture( GL_TEXTURE_2D, 0 );
		glBindTexture( GL_TEXTURE_2D_ARRAY, 0 );
		readTexture = makeTexture( 4, 4, nullptr );
		glGenFramebuffers( 1, &readFBO );
		glBindFramebuffer( GL_FRAMEBUFFER, readFBO );
		glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, readTexture, 0 );
		glBindFramebuffer( GL_FRAMEBUFFER, 0 );
		return program != 0;
	}

	void Destroy()
	{
		Clean();
		glDeleteProgram( program );
		glDeleteVertexArrays( 1, &vao );
		glDeleteBuffers( 1, &vbo );
		glDeleteBuffers( 1, &packBuffer );
		glDeleteBuffers( 1, &unpackBuffer );
		glDeleteTextures( kUnits, tex2D );
		glDeleteTextures( kUnits, texArray );
		glDeleteFramebuffers( 1, &readFBO );
		glDeleteTextures( 1, &readTexture );
	}

	/// Bind all of it, as a host might have it when it calls the plugin.
	void Apply() const
	{
		for( int u = 0; u < kUnits; ++u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glBindTexture( GL_TEXTURE_2D, tex2D[ u ] );
			glBindTexture( GL_TEXTURE_2D_ARRAY, texArray[ u ] );
		}
		glActiveTexture( GL_TEXTURE3 );
		glUseProgram( program );
		glBindVertexArray( vao );
		glBindBuffer( GL_ARRAY_BUFFER, vbo );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, packBuffer );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, unpackBuffer );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, drawFBO );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, readFBO );
		glPixelStorei( GL_PACK_ALIGNMENT, 1 );
		glPixelStorei( GL_PACK_ROW_LENGTH, 7 );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 2 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 5 );
		glViewport( 0, 0, w, h );
		glClearColor( 0.2f, 0.3f, 0.4f, 0.5f );
		glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE );
		glEnable( GL_BLEND );
		glBlendFuncSeparate( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO );
		glEnable( GL_DEPTH_TEST );
		glEnable( GL_SCISSOR_TEST );
		glScissor( 0, 0, std::max( 1, w / 4 ), std::max( 1, h / 4 ) );
		glEnable( GL_CULL_FACE );
		glCullFace( GL_FRONT_AND_BACK );
		glEnable( GL_PROGRAM_POINT_SIZE );
	}

	/// What is no longer as Apply() left it, by name.
	std::string Changed() const
	{
		std::string what;
		auto expect = [ & ]( bool ok, const char* name ) {
			if( !ok && what.find( name ) == std::string::npos )
				what += std::string( " " ) + name;
		};
		GLint active = 0;
		glGetIntegerv( GL_ACTIVE_TEXTURE, &active );
		expect( active == GL_TEXTURE3, "active-unit" );
		for( int u = 0; u < kUnits; ++u )
		{
			GLint t2 = 0, ta = 0;
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &t2 );
			glGetIntegerv( GL_TEXTURE_BINDING_2D_ARRAY, &ta );
			expect( t2 == static_cast< GLint >( tex2D[ u ] ), fmt( "unit-%d-2D", u ).c_str() );
			expect( ta == static_cast< GLint >( texArray[ u ] ), fmt( "unit-%d-array", u ).c_str() );
		}
		glActiveTexture( static_cast< GLenum >( active ) );
		GLint v[ 4 ] = {}, value = 0;
		glGetIntegerv( GL_CURRENT_PROGRAM, &value );
		expect( value == static_cast< GLint >( program ), "program" );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &value );
		expect( value == static_cast< GLint >( vao ), "vertex-array" );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &value );
		expect( value == static_cast< GLint >( vbo ), "array-buffer" );
		glGetIntegerv( GL_PIXEL_PACK_BUFFER_BINDING, &value );
		expect( value == static_cast< GLint >( packBuffer ), "pack-buffer" );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &value );
		expect( value == static_cast< GLint >( unpackBuffer ), "unpack-buffer" );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &value );
		expect( value == static_cast< GLint >( drawFBO ), "draw-framebuffer" );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &value );
		expect( value == static_cast< GLint >( readFBO ), "read-framebuffer" );
		glGetIntegerv( GL_PACK_ALIGNMENT, &value );
		expect( value == 1, "pack-alignment" );
		glGetIntegerv( GL_PACK_ROW_LENGTH, &value );
		expect( value == 7, "pack-row-length" );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &value );
		expect( value == 2, "unpack-alignment" );
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &value );
		expect( value == 5, "unpack-row-length" );
		glGetIntegerv( GL_VIEWPORT, v );
		expect( v[ 0 ] == 0 && v[ 1 ] == 0 && v[ 2 ] == w && v[ 3 ] == h, "viewport" );
		GLfloat clear[ 4 ] = {};
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clear );
		expect( clear[ 0 ] == 0.2f && clear[ 1 ] == 0.3f && clear[ 2 ] == 0.4f && clear[ 3 ] == 0.5f, "clear-colour" );
		GLboolean mask[ 4 ] = {};
		glGetBooleanv( GL_COLOR_WRITEMASK, mask );
		expect( mask[ 0 ] && mask[ 1 ] && mask[ 2 ] && !mask[ 3 ], "colour-mask" );
		GLint src = 0, dst = 0, srcA = 0, dstA = 0;
		glGetIntegerv( GL_BLEND_SRC_RGB, &src );
		glGetIntegerv( GL_BLEND_DST_RGB, &dst );
		glGetIntegerv( GL_BLEND_SRC_ALPHA, &srcA );
		glGetIntegerv( GL_BLEND_DST_ALPHA, &dstA );
		expect( glIsEnabled( GL_BLEND ) && src == GL_SRC_ALPHA && dst == GL_ONE_MINUS_SRC_ALPHA && srcA == GL_ONE && dstA == GL_ZERO, "blend" );
		expect( glIsEnabled( GL_DEPTH_TEST ), "depth-test" );
		expect( glIsEnabled( GL_SCISSOR_TEST ), "scissor" );
		expect( glIsEnabled( GL_CULL_FACE ), "cull-face" );
		expect( glIsEnabled( GL_PROGRAM_POINT_SIZE ), "program-point-size" );
		return what;
	}

	/// Back to the defaults the harness draws and reads back with.
	static void Clean()
	{
		for( int u = kUnits - 1; u >= 0; --u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glBindTexture( GL_TEXTURE_2D, 0 );
			glBindTexture( GL_TEXTURE_2D_ARRAY, 0 );
		}
		glUseProgram( 0 );
		glBindVertexArray( 0 );
		glBindBuffer( GL_ARRAY_BUFFER, 0 );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, 0 );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		glBindFramebuffer( GL_FRAMEBUFFER, 0 );
		glPixelStorei( GL_PACK_ALIGNMENT, 4 );
		glPixelStorei( GL_PACK_ROW_LENGTH, 0 );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
		glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
		glDisable( GL_BLEND );
		glBlendFuncSeparate( GL_ONE, GL_ZERO, GL_ONE, GL_ZERO );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_SCISSOR_TEST );
		glDisable( GL_CULL_FACE );
		glCullFace( GL_BACK );
		glDisable( GL_PROGRAM_POINT_SIZE );
	}
};
} // namespace

int runGlState( const Perturb& perturb )
{
	std::printf( "\n=== glstate: a host's GL state, every piece of it dirtied, comes back from InitGL, ProcessOpenGL and DeInitGL as it was, "
	             "and none of it reaches the picture\n" );
	const Raster raster = kRasters.back();
	const int w = raster.w, h = raster.h;
	for( int persistence : { 0, 1 } )
	{
		auto setUp = [ & ]( Rig& rig ) {
			hook( rig, perturb );
			rig.Set( PT_PERSISTENCE, persistence ? ParamFromPersistence( 0.1 ) : 0.0f );
			rig.Set( PT_TRIGGER, static_cast< float >( Trigger::Rate ) );
			rig.Set( PT_RATE, ParamFromRate( 30.0 ) );
			rig.Set( PT_ROOM_LIGHT, 0.3f );
		};
		//The reference: a clean host.
		Rig clean;
		if( !clean.Init( w, h ) )
			return 1;
		setUp( clean );
		//The same, under a host that keeps all of its state bound.
		Rig dirty;
		DirtyHost host;
		if( !dirty.attach( w, h ) || !host.Create( dirty.outputFBO, w, h ) )
			return 1;
		FFGLViewportStruct viewport = {};
		viewport.width              = static_cast< FFUInt32 >( w );
		viewport.height             = static_cast< FFUInt32 >( h );
		host.Apply();
		const bool initialised   = dirty.plugin.InitGL( &viewport ) == FF_SUCCESS;
		const std::string onInit = host.Changed();
		DirtyHost::Clean();
		if( !initialised )
		{
			Check( false, fmt( "Persistence %s: InitGL failed under a host's state", persistence ? "on" : "off" ) );
			host.Destroy();
			continue;
		}
		dirty.plugin.SetClockScaleForTest( 1.0 );
		setUp( dirty );

		std::string onDraw;
		int failedDraws = 0, differ = 0, worstPixels = 0;
		Floats picture;
		for( int f = 0; f < 30; ++f )
		{
			lookClip( f, w, h, picture );
			if( !clean.Render( 1 ) )
				return 1;
			dirty.Upload( picture );
			glBindFramebuffer( GL_FRAMEBUFFER, dirty.outputFBO );
			glViewport( 0, 0, w, h );
			glClearColor( 0.0f, 0.0f, 0.0f, 0.0f );
			glClear( GL_COLOR_BUFFER_BIT );
			host.Apply();
			dirty.plugin.SetTime( dirty.Seconds( f ) );
			dirty.plugin.SetBeatInfo( 120.0f, static_cast< float >( std::fmod( dirty.Seconds( f ) * 0.5, 1.0 ) ) );
			failedDraws += dirty.plugin.ProcessOpenGL( &dirty.process ) != FF_SUCCESS;
			const std::string piece = host.Changed();
			if( !piece.empty() && onDraw.find( piece ) == std::string::npos )
				onDraw += piece;
			DirtyHost::Clean();
			const int pixels = differingPixels( clean.Output(), dirty.Output() );
			differ += pixels != 0;
			worstPixels = std::max( worstPixels, pixels );
		}
		host.Apply();
		dirty.plugin.DeInitGL();
		const std::string onDeInit = host.Changed();
		host.Destroy();
		Check( onInit.empty(), fmt( "Persistence %s, InitGL: changed%s", persistence ? "on" : "off", onInit.empty() ? " nothing" : onInit.c_str() ) );
		Check( onDraw.empty() && failedDraws == 0,
		       fmt( "Persistence %s, 30 frames of ProcessOpenGL, cards printing at 30 Hz: changed%s; %d draws failed", persistence ? "on" : "off",
		            onDraw.empty() ? " nothing" : onDraw.c_str(), failedDraws ) );
		Check( differ == 0, fmt( "Persistence %s: %d of 30 frames differ from a clean host's (worst %d pixels): blend, depth, scissor, cull, "
		                         "a colour mask without alpha and a short pixel unpack buffer, none reach the picture",
		                         persistence ? "on" : "off", differ, worstPixels ) );
		Check( onDeInit.empty(), fmt( "Persistence %s, DeInitGL: changed%s", persistence ? "on" : "off", onDeInit.empty() ? " nothing" : onDeInit.c_str() ) );
	}
	return Verdict();
}

//===========================================================================
// --diag: constructing the plugin touches no disk and takes microseconds;
// InitGL makes the log's folder with mkdir(2) -- under a path with a quote,
// a space and a $ in it -- and the log is written.
//===========================================================================
int runDiag( const Perturb& )
{
	std::printf( "\n=== diag: the constructor touches no disk and takes microseconds; InitGL makes the log folder with mkdir(2), "
	             "even with a quote in its path, and writes the log\n" );
	if( !diag::logPath().empty() )
	{
		Check( false, "the log is already open in this process: run zttest --diag on its own" );
		return Verdict();
	}
	const char* tmp      = std::getenv( "TMPDIR" );
	std::string templ    = std::string( tmp && *tmp ? tmp : "/tmp" ) + "/zttest-diag.XXXXXX";
	std::vector< char > buffer( templ.begin(), templ.end() );
	buffer.push_back( '\0' );
	if( mkdtemp( buffer.data() ) == nullptr )
		return 1;
	const std::string root = buffer.data();
	const std::string odd  = root + "/it's a \"log\" $HOME";
	const std::string dir  = odd + "/zoetrope";
	setenv( "ZOETROPE_LOG_DIR", dir.c_str(), 1 );

	//The first constructor in the process, as Arena's is.
	const auto t0               = std::chrono::steady_clock::now();
	auto* constructed           = new ZoetropePlugin();
	const auto t1               = std::chrono::steady_clock::now();
	const double constructUs    = std::chrono::duration< double, std::micro >( t1 - t0 ).count();
	struct stat info            = {};
	const bool touched          = stat( odd.c_str(), &info ) == 0;
	delete constructed;
	Check( constructUs < 1000.0 && !touched,
	       fmt( "the first constructor: %.0f us (limit 1000), and the log folder %s", constructUs, touched ? "MADE (it must wait for InitGL)" : "not made" ) );

	bool initialised = false;
	double initUs    = 0.0;
	{
		Rig rig;
		const auto i0 = std::chrono::steady_clock::now();
		initialised   = rig.Init( 160, 90 );
		initUs        = std::chrono::duration< double, std::micro >( std::chrono::steady_clock::now() - i0 ).count();
	}
	const std::string path = diag::logPath();
	std::ifstream log( path );
	std::string text( ( std::istreambuf_iterator< char >( log ) ), std::istreambuf_iterator< char >() );
	const bool loaded = text.find( "plugin loaded build=" ) != std::string::npos;
	const bool ready  = text.find( "initialised" ) != std::string::npos;
	Check( initialised && loaded && ready,
	       fmt( "ZOETROPE_LOG_DIR under '%s': InitGL %s in %.1f ms, the log %s%s", odd.c_str(), initialised ? "succeeded" : "FAILED",
	            initUs * 1e-3, log ? "written" : "NOT WRITTEN (its folder was never made)",
	            log ? fmt( " (%s, %s)", loaded ? "the build line" : "no build line", ready ? "initialised" : "no 'initialised'" ).c_str() : "" ) );
	log.close();
	unlink( path.c_str() );
	rmdir( dir.c_str() );
	rmdir( odd.c_str() );
	rmdir( root.c_str() );
	return Verdict();
}

//===========================================================================
// --keyed: Resolume hands an effect its clip premultiplied. A keyed clip is
// printed onto the card stock: transparent prints nothing (the bare stock
// of the margin round it), half alpha half of each, opaque the clip.
//===========================================================================
int runKeyed( const Perturb& perturb )
{
	std::printf( "\n=== keyed: a keyed clip prints onto the card stock -- transparent shows the stock (as the margin does), half alpha "
	             "half of each, opaque the clip\n" );
	struct Case
	{
		const char* name;
		float rgb;  ///< premultiplied
		float alpha;
	};
	const Case cases[] = {
		{ "transparent", 0.0f, 0.0f },
		{ "half alpha, white", 0.5f, 0.5f },
		{ "half alpha, grey", 0.25f, 0.5f },
		{ "a quarter alpha, white", 0.25f, 0.25f },
		{ "opaque white", 1.0f, 1.0f },
		{ "opaque grey", 0.5f, 1.0f },
	};
	constexpr double kStockAlbedo = 0.5;
	for( const Raster& raster : kRasters )
	{
		std::string seen;
		double worst = 0.0;
		for( const Case& c : cases )
		{
			const float rgb = c.rgb, alpha = c.alpha;
			auto keyed      = [ rgb, alpha ]( int, int width, int height, Floats& out ) {
                out.assign( static_cast< size_t >( width ) * height * 4, rgb );
                for( size_t i = 3; i < out.size(); i += 4 )
                    out[ i ] = alpha;
			};
			Rig rig;
			if( !startRig( rig, raster, keyed, perturb ) || !printAll( rig, 8 ) || !rig.Render( 2 ) )
				return 1;
			const Geometry g   = rig.plugin.LastGeometry();
			const double angle = rig.plugin.DiscState().Angle();
			std::vector< size_t > inside;
			for( int j = 0; j < rig.height; ++j )
				for( int i = 0; i < rig.width; ++i )
				{
					const double x = i + 0.5 - g.centreX, y = j + 0.5 - g.centreY;
					const double r = std::hypot( x, y );
					const double phi = wrapTo( clockwise( x, y ) - angle, g.pitch );
					if( std::fabs( r * std::sin( phi ) ) < 0.5 * g.printHalfWidth && std::fabs( r * std::cos( phi ) - g.ring ) < 0.5 * g.printHalfHeight )
						inside.push_back( static_cast< size_t >( j ) * rig.width + i );
				}
			//One flash at Strobe 1 shows each card at its albedo.
			if( !rig.Fire() )
				return 1;
			const Picture p = pictureOf( rig );
			double mean     = 0.0;
			for( size_t index : inside )
				mean += p.light[ index ];
			mean /= std::max< size_t >( inside.size(), 1 );
			const double straight = alpha > 0.0f ? static_cast< double >( rgb ) / alpha : 0.0;
			const double expect   = alpha * linearOf( straight ) + ( 1.0 - alpha ) * kStockAlbedo;
			worst                 = std::max( worst, std::fabs( mean - expect ) );
			seen += fmt( " %s %.4f (want %.4f);", c.name, mean, expect );
		}
		//The print is half float (2^-11 of it), the encode and its inverse a
		//few float ULPs.
		Check( worst < 1e-3, fmt( "%dx%d, one flash at Strobe 1 on prints of a flat keyed clip:%s worst %.1e (tolerance 1e-3)", raster.w,
		                          raster.h, seen.c_str(), worst ) );
	}
	return Verdict();
}
