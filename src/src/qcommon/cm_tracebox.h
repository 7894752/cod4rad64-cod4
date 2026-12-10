/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - box trace against trace extents (qcommon/cm_tracebox).
===========================================================================
*/
#ifndef CM_TRACEBOX_H
#define CM_TRACEBOX_H

struct TraceExtents
{
	float start[3];
	float end[3];
	float invDelta[3];
};

void CM_CalcTraceExtents( TraceExtents *extents );
int CM_TraceBox( const TraceExtents *extents, const float mins[3], const float maxs[3], float fraction );

#endif
