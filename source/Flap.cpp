#include "Flap.h"

#include <algorithm>
#include <cmath>
#include <mutex>

namespace splitflap
{
namespace
{
constexpr double kPi = 3.14159265358979323846;

/// RK4 step, dimensionless. The model's acceleration only.
struct Ode
{
	const FlapModel& model;
	double accel( double theta ) const
	{
		if( model.constantAcceleration )
			return 1.0;
		return model.gravityScale * std::sin( theta );
	}
	void step( double& theta, double& omega, double h ) const
	{
		const double k1t = omega, k1w = accel( theta );
		const double k2t = omega + 0.5 * h * k1w, k2w = accel( theta + 0.5 * h * k1t );
		const double k3t = omega + 0.5 * h * k2w, k3w = accel( theta + 0.5 * h * k2t );
		const double k4t = omega + h * k3w, k4w = accel( theta + h * k3t );
		theta += h / 6.0 * ( k1t + 2.0 * k2t + 2.0 * k3t + k4t );
		omega += h / 6.0 * ( k1w + 2.0 * k2w + 2.0 * k3w + k4w );
	}
};

constexpr double kStep = 1.0e-4;

/// The dimensionless time from release to the first arrival at pi, with no
/// bounce: the reference every table is scaled by.
double fallTime( const FlapModel& model )
{
	Ode ode { model };
	double theta = model.releaseAngle, omega = 0.0, t = 0.0;
	for( int i = 0; i < 20000000; ++i )
	{
		const double prevTheta = theta;
		ode.step( theta, omega, kStep );
		t += kStep;
		if( theta >= kPi )
		{
			// Interpolate the crossing inside the step rather than taking the
			// step's end: a sampled comparator errs in one direction.
			const double f = ( kPi - prevTheta ) / ( theta - prevTheta );
			return t - kStep + f * kStep;
		}
	}
	return t;
}

/// The part of a solve that Bounce cannot change: the reference fall time
/// and the fall from release to the first arrival at the stop. Restitution
/// enters only at an impact, so every Bounce shares it. Solved once per
/// model shape and kept: it was two of a solve's three integrations, about
/// 2.6 ms of every Bounce change on the GL thread (`sftest --bench`).
struct FirstFall
{
	double releaseAngle       = 0.0;
	double gravityScale       = 0.0;
	bool constantAcceleration = false;

	double reference = 0.0;
	std::vector< double > fine;///< samples up to, not including, the impact step's
	bool impact = false;       ///< false: the span ran out before the stop was reached
	double t = 0.0, theta = 0.0, omega = 0.0;
	double prevTheta = 0.0, prevOmega = 0.0;///< the state the impact step started from
};

bool sameFall( const FirstFall& f, const FlapModel& model )
{
	return f.releaseAngle == model.releaseAngle && f.gravityScale == model.gravityScale
	       && f.constantAcceleration == model.constantAcceleration;
}

FirstFall solveFirstFall( const FlapModel& model )
{
	FirstFall f;
	f.releaseAngle         = model.releaseAngle;
	f.gravityScale         = model.gravityScale;
	f.constantAcceleration = model.constantAcceleration;

	// The scaling is always the NOMINAL model's fall time, so a perturbed
	// model lands at a different flip unit -- which is what the negative
	// control asserts on.
	FlapModel nominal;
	nominal.releaseAngle = model.releaseAngle;
	f.reference          = fallTime( nominal );

	Ode ode { model };
	double theta = model.releaseAngle, omega = 0.0, t = 0.0;
	const double tEnd = FlapCurve::kSpan * f.reference;
	f.fine.reserve( static_cast< size_t >( tEnd / kStep ) + 2 );
	f.fine.push_back( theta );
	while( t < tEnd )
	{
		const double prevTheta = theta, prevOmega = omega;
		ode.step( theta, omega, kStep );
		t += kStep;
		if( theta >= kPi )
		{
			f.impact    = true;
			f.prevTheta = prevTheta;
			f.prevOmega = prevOmega;
			break;
		}
		f.fine.push_back( theta );
	}
	f.t     = t;
	f.theta = theta;
	f.omega = omega;
	return f;
}
} // namespace

FlapCurve SolveFlap( const FlapModel& model )
{
	Ode ode { model };

	// Half a degree of rebound amplitude, as an angular velocity: for a small
	// swing about the stop, 1/2 w^2 = 1 - cos(phi) ~ phi^2 / 2, so w = phi.
	const double stopVelocity = 0.5 * kPi / 180.0;

	bool pinned     = false;
	double pinnedAt = 0.0;
	double theta = 0.0, omega = 0.0, t = 0.0;

	// Impact inside the step just taken from (prevTheta, prevOmega). Land at
	// the interpolated instant, reverse and shrink the velocity, then finish
	// the step from there.
	auto impact = [ & ]( double prevTheta, double prevOmega ) {
		const double f    = ( kPi - prevTheta ) / ( theta - prevTheta );
		const double tHit = f * kStep;
		double wHit       = prevOmega + f * ( omega - prevOmega );
		wHit              = -model.restitution * wHit;
		if( -wHit < stopVelocity )
		{
			pinned   = true;
			pinnedAt = t - kStep + tHit;
			theta    = kPi;
			omega    = 0.0;
		}
		else
		{
			theta = kPi;
			omega = wHit;
			ode.step( theta, omega, kStep - tHit );
			if( theta > kPi )
				theta = kPi;
		}
	};

	// The fall to the first impact, from the cache; the step that reaches the
	// stop is taken there and its impact handled here, with this restitution.
	double reference = 0.0;
	std::vector< double > fine;
	bool firstImpact = false;
	double firstPrevTheta = 0.0, firstPrevOmega = 0.0;
	{
		static std::mutex mutex;
		static FirstFall cache;
		std::lock_guard< std::mutex > lock( mutex );
		if( !sameFall( cache, model ) || cache.fine.empty() )
			cache = solveFirstFall( model );
		reference = cache.reference;
		fine.reserve( static_cast< size_t >( FlapCurve::kSpan * reference / kStep ) + 2 );
		fine.assign( cache.fine.begin(), cache.fine.end() );
		t              = cache.t;
		theta          = cache.theta;
		omega          = cache.omega;
		firstImpact    = cache.impact;
		firstPrevTheta = cache.prevTheta;
		firstPrevOmega = cache.prevOmega;
	}
	const double tEnd = FlapCurve::kSpan * reference;

	if( firstImpact )
	{
		impact( firstPrevTheta, firstPrevOmega );
		fine.push_back( theta );
	}
	while( t < tEnd )
	{
		if( pinned )
		{
			fine.push_back( kPi );
			t += kStep;
			continue;
		}
		const double prevTheta = theta, prevOmega = omega;
		ode.step( theta, omega, kStep );
		t += kStep;
		if( theta >= kPi )
			impact( prevTheta, prevOmega );
		fine.push_back( theta );
	}

	FlapCurve curve;
	curve.mFallTime  = reference;
	curve.mBounceEnd = pinned ? pinnedAt / reference : FlapCurve::kSpan;
	curve.mTable.resize( static_cast< size_t >( FlapCurve::kSamples ) );
	for( int i = 0; i < FlapCurve::kSamples; ++i )
	{
		const double u  = FlapCurve::kSpan * static_cast< double >( i ) / static_cast< double >( FlapCurve::kSamples - 1 );
		const double tt = u * reference;
		const double fi = tt / kStep;
		const size_t k  = static_cast< size_t >( std::floor( fi ) );
		double value;
		if( k + 1 >= fine.size() )
			value = fine.back();
		else
		{
			const double w = fi - static_cast< double >( k );
			value          = fine[ k ] + ( fine[ k + 1 ] - fine[ k ] ) * w;
		}
		curve.mTable[ static_cast< size_t >( i ) ] = static_cast< float >( std::min( value, kPi ) );
	}
	// The stop is exactly pi from the last bounce on, so a settled board is
	// bit-identical frame to frame rather than creeping by an ulp.
	if( pinned )
	{
		const int from = static_cast< int >( std::ceil( curve.mBounceEnd / FlapCurve::kSpan * ( FlapCurve::kSamples - 1 ) ) );
		for( int i = std::max( from, 0 ); i < FlapCurve::kSamples; ++i )
			curve.mTable[ static_cast< size_t >( i ) ] = static_cast< float >( kPi );
	}
	return curve;
}

float FlapCurve::angleAt( double u ) const
{
	// The same arithmetic as the board shader's curveAngle(): float index,
	// floor, two fetches, mix( a, b, w ) = a * ( 1 - w ) + b * w.
	const float f = static_cast< float >( std::min( std::max( u / kSpan, 0.0 ), 1.0 ) ) * static_cast< float >( kSamples - 1 );
	int i         = static_cast< int >( std::floor( f ) );
	i             = std::min( std::max( i, 0 ), kSamples - 1 );
	const int j   = std::min( i + 1, kSamples - 1 );
	const float w = f - static_cast< float >( i );
	const float a = mTable[ static_cast< size_t >( i ) ];
	const float b = mTable[ static_cast< size_t >( j ) ];
	return a * ( 1.0f - w ) + b * w;
}

} // namespace splitflap
