// tris.h: triangle surface records shared by tris.cpp and the tris_*.cpp files.
// Type and field names are GUESSED unless an assert text names them (surf->verts.w / .auxData, surf->transient.wOrig,
// surf->holeCount, props->coalesceChain, surf->visGroupPrev / visGroupNext).

#ifndef __TRIS_H__
#define __TRIS_H__

struct triVerts_t
{
	winding_t			*w;
	void				*auxData;
};

struct triSurfProps_t;

struct triPropsLink_t
{
	triSurfProps_t		*props;
	triPropsLink_t		*next;
};

struct triSurfProps_t
{
	shaderInfo_t		*si;
	int					lightmapNum;
	float				smoothAngle;
	float				texVecs[2][4];
	float				lmapVecs[2][4];
	float				colorVecs[4][4];
	float				gridSize;
	byte				noDraw;
	byte				twoSided;
	vec4_t				plane;
	triPropsLink_t		*coalesceChain;
	triSurfProps_t		*next;
};

struct intWinding_t
{
	int					ptCount;
	void				*auxData;
	int					pts[4];			// variable sized
};

struct triSurf_t
{
	int					auxElemSize;
	triVerts_t			verts;
	triSurfProps_t		*props;
	vec3_t				mins;
	vec3_t				maxs;
	union
	{
		winding_t		*wOrig;
	} transient;
	triSurf_t			*visGroupPrev;
	triSurf_t			*visGroupNext;
	triSurf_t			*gridPrev;
	triSurf_t			*gridNext;
	int					holeCount;
	triVerts_t			*holes;
};


void LinkTriSurfIntoGridTree( triSurf_t *surf );
void UnlinkTriSurfFromGridTree( triSurf_t *surf );
void ForEachTriSurfInBounds( const vec3_t mins, const vec3_t maxs, void (*callback)( triSurf_t *surf ) );
int CountTriSurfsInBounds( const vec3_t mins, const vec3_t maxs, int maxCount );
void BuildGridTree( const vec3_t mins, const vec3_t maxs );

void LinkDrawTriSurfListIntoGridTree( triSurf_t *list );
void SetTJuncEpsilon( float epsilon );
void SetTJuncUseGrid( bool useGrid );
void SetTJuncAuxElemSize( int auxElemSize );
void FixTJunctionsInBounds( const vec3_t mins, const vec3_t maxs );

void FreeTriVerts( triVerts_t *verts );
triSurf_t *AllocTriSurf( winding_t *w, void *auxData, int auxElemSize, triSurfProps_t *props );
triSurf_t *CopyTriSurf( const triSurf_t *surf );
triSurf_t *AddTriSurfToList( winding_t *w, void *auxData, int auxElemSize, triSurfProps_t *props, triSurf_t **listHead );
void UnlinkTriSurf( triSurf_t *surf, triSurf_t **listHead );
void FreeTriSurf( triSurf_t *surf );
bool TriSurfPropsMatch( const triSurfProps_t *props0, const triSurfProps_t *props1, const winding_t *w );
triSurf_t *InsertTriSurfAfter( triVerts_t verts, int auxElemSize, triSurfProps_t *props, triSurf_t *prev );
void ClipTriVertsEpsilon( const triVerts_t *in, int auxElemSize, const vec3_t normal, float dist, float epsilon, triVerts_t *front, triVerts_t *back );
extern void (*lerpAuxDataCallback)( const void *auxData0, const void *auxData1, double lerp, void *auxDataOut );

void CoalesceTriSurfs( triSurf_t **listHead );

int ChooseSplitAxes( const vec3_t mins, const vec3_t maxs, int axes[3] );

#line 107
inline bool AuxDataOverlaps( int auxElemSize, const void *from, int fromIndex, const void *to, int toIndex, int copyCount )
{
	const byte	*fromData;
	const byte	*toData;
	int			byteCount;

	fromData = (const byte *)from + fromIndex * auxElemSize;
	toData = (const byte *)to + toIndex * auxElemSize;
	byteCount = copyCount * auxElemSize;
	if ( fromData + byteCount <= toData )
		return false;
	if ( toData + byteCount <= fromData )
		return false;
	return true;
}

inline void CopyAuxData( int auxElemSize, const void *from, int fromIndex, int copyCount, void *to, int toIndex )
{
	assert( !AuxDataOverlaps( auxElemSize, from, fromIndex, to, toIndex, copyCount ) );
	memcpy( (byte *)to + toIndex * auxElemSize, (const byte *)from + fromIndex * auxElemSize, copyCount * auxElemSize );
}

#endif
