/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - box trace against trace extents (qcommon/cm_tracebox).
===========================================================================
*/
#include "../universal/com_math.h"
#include "../universal/assertive.h"
#include "cm_tracebox.h"
#line 10
/*
=============
CM_CalcTraceExtents
=============
*/
void CM_CalcTraceExtents( TraceExtents *extents )
{
	int i;
	float diff;

	for ( i = 0; i < ARRAY_COUNT( extents->start ); i++ )
	{
		diff = extents->start[i] - extents->end[i];
		extents->invDelta[i] = diff != 0.0f ? 1.0f / diff : 0.0f;
	}
}

#line 24
/*
=============
CM_TraceBox
=============
*/
int CM_TraceBox( const TraceExtents *extents, const float mins[3], const float maxs[3], float fraction )
{
	float enterFrac;
	float leaveFrac;
	float sign;
	const float *bounds;
	int i;
	float dist1;
	float dist2;
	float frac;

	enterFrac = 0.0f;
	leaveFrac = fraction;
	sign = -1.0f;
	bounds = mins;
	for ( ;; )
	{
#line 46 "C:\\trees\\cod3\\cod3src\\src\\qcommon\\cm_tracebox.cpp"
		assertVec3NotNaN( bounds );
		for ( i = 0; i < 3; i++ )
		{
			dist1 = ( extents->start[i] - bounds[i] ) * sign;
			dist2 = ( extents->end[i] - bounds[i] ) * sign;
			if ( dist1 > 0.0f )
			{
				if ( dist2 > 0.0f )
					return 1;
				frac = dist1 * extents->invDelta[i] * sign;
				if ( frac >= leaveFrac )
					return 1;
				enterFrac = I_fmax( enterFrac, frac );
			}
			else if ( dist2 > 0.0f )
			{
				frac = dist1 * extents->invDelta[i] * sign;
				if ( enterFrac >= frac )
					return 1;
				leaveFrac = I_fmin( leaveFrac, frac );
			}
		}
		if ( sign == 1.0f )
			return 0;
		sign = 1.0f;
		bounds = maxs;
	}
}


int CM_TraceSphere( const TraceExtents *extents, const float origin[3], float radius, float fraction )
{
	float offset[3];
	float delta[3];
	float lengthSq;
	float frac;
	float closest[3];

	Vec3Sub( origin, extents->start, offset );
	Vec3Sub( extents->end, extents->start, delta );
	lengthSq = Vec3LengthSq( delta );
	if ( -lengthSq >= 0.0f )
		lengthSq = 1.0f;
	else
	{
#line 100 "C:\\trees\\cod3\\cod3src\\src\\qcommon\\cm_tracebox.cpp"
		assert( lengthSq );
	}
	frac = Vec3Dot( offset, delta );
	frac = I_fclamp( frac / lengthSq, 0.0f, fraction );
	Vec3Mad( offset, -frac, delta, closest );
	lengthSq = Vec3LengthSq( closest );
	if ( radius * radius <= lengthSq )
		return 1;
	return 0;
}

int marker_cm_tracebox;
