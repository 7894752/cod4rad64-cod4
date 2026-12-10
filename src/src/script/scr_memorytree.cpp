#line 1 "C:\\trees\\cod3\\cod3src\\src\\script\\scr_memorytree.cpp"
/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - script memory tree (src/script/scr_memorytree.cpp).
===========================================================================
*/
#line 8
#include <string.h>
#include "../../common/q_shared.h"
#include "../../common/con_channels.h"
#include "scr_stringlist.h"
#include "../universal/assertive.h"

#include "scr_memorytree.h"
#define NUM_BUCKETS			256

#line 19
struct MemoryNode
{
	unsigned short prev;
	unsigned short next;
	unsigned int padding[2];
};

/*
=============
__declspec
=============
*/
typedef struct __declspec(align(128))
{
	MemoryNode nodes[MEMORY_NODE_COUNT];
	unsigned char leftBits[NUM_BUCKETS];
	unsigned char numBits[NUM_BUCKETS];
	unsigned char logBits[NUM_BUCKETS];
	unsigned short head[MEMORY_NODE_BITS + 1];
	int totalAlloc;
	int totalAllocBuckets;
} scrMemTreeGlob_t;

struct scrMemTreeDebugGlob_t
{
	unsigned char mt_usage[MEMORY_NODE_COUNT];
	unsigned char mt_usage_size[MEMORY_NODE_COUNT];
};


static const char *mt_type_names[MT_TYPE_COUNT] =
{
	"empty",
	"thread",
	"vector",
	"notetrack",
	"anim tree",
	"small anim tree",
	"external",
	"temp",
	"surface",
	"anim part",
	"model part",
	"model part map",
	"duplicate parts",
	"model list",
	"script parse",
	"script string",
	"class",
	"tag info",
	"animscripted",
	"config string",
	"debugger string",
	"generic",
};

scrMemTreePub_t scrMemTreePub;
static scrMemTreeGlob_t scrMemTreeGlob;
static scrMemTreeDebugGlob_t scrMemTreeDebugGlob;

void Com_Printf( int channel, const char *format, ... );
bool Sys_IsMainThread( void );

static int MT_GetSubTreeSize( int nodeNum )
{
	MemoryNode *node;

	if ( !nodeNum )
		return 0;
	node = &scrMemTreeGlob.nodes[nodeNum];
	return MT_GetSubTreeSize( node->prev ) + MT_GetSubTreeSize( node->next ) + 1;
}

/*
=============
MT_NodeInfoString
=============
*/
static const char *MT_NodeInfoString( unsigned int nodeNum )
{
	int type;

	type = scrMemTreeDebugGlob.mt_usage[nodeNum];
	if ( !type )
		return "<FREE>";
	return va( "%s: '%s' (%d)", mt_type_names[type], SL_DebugConvertToString( nodeNum ), scrMemTreeDebugGlob.mt_usage_size[nodeNum] );
}

void MT_DumpTree( void )
{
	int size;
	int subTreeSize;
	int totalAlloc;
	int totalAllocBuckets;
	int totalBuckets;
	int mt_type_usage[MT_TYPE_COUNT];
	unsigned int nodeNum;

	memset( mt_type_usage, 0, sizeof( mt_type_usage ) );
	Com_Printf( CON_CHANNEL_PARSERSCRIPT, "********************************\n" );
	totalAlloc = 0;
	totalAllocBuckets = 0;
	for ( nodeNum = 0; nodeNum < MEMORY_NODE_COUNT; ++nodeNum )
	{
		int type = scrMemTreeDebugGlob.mt_usage[nodeNum];
		if ( type )
		{
			Com_Printf( CON_CHANNEL_PARSERSCRIPT, "%s\n", MT_NodeInfoString( nodeNum ) );
			size = 1 << scrMemTreeDebugGlob.mt_usage_size[nodeNum];
			++totalAlloc;
			totalAllocBuckets += size;
			mt_type_usage[type] += size;
		}
	}
#line 178
	assert( scrMemTreeGlob.totalAlloc == totalAlloc );
	assert( scrMemTreeGlob.totalAllocBuckets == totalAllocBuckets );

	Com_Printf( CON_CHANNEL_PARSERSCRIPT, "********************************\n" );
	totalBuckets = scrMemTreeGlob.totalAllocBuckets;
	for ( size = 0; size <= MEMORY_NODE_BITS; ++size )
	{
		subTreeSize = MT_GetSubTreeSize( scrMemTreeGlob.head[size] );
		totalBuckets += subTreeSize * ( 1 << size );
		Com_Printf( CON_CHANNEL_PARSERSCRIPT, "%d subtree has %d * %d = %d free buckets\n",
			size, subTreeSize, 1 << size, subTreeSize * ( 1 << size ) );
	}

	Com_Printf( CON_CHANNEL_PARSERSCRIPT, "********************************\n" );
	for ( int type = 1; type < MT_TYPE_COUNT; ++type )
		Com_Printf( CON_CHANNEL_PARSERSCRIPT, "'%s' allocated: %d\n", mt_type_names[type], mt_type_usage[type] );

	Com_Printf( CON_CHANNEL_PARSERSCRIPT, "********************************\n" );
	Com_Printf( CON_CHANNEL_PARSERSCRIPT, "total memory alloc buckets: %d (%d instances)\n",
		scrMemTreeGlob.totalAllocBuckets, scrMemTreeGlob.totalAlloc );
	Com_Printf( CON_CHANNEL_PARSERSCRIPT, "total memory free buckets: %d\n",
		( 1 << MEMORY_NODE_BITS ) - 1 - scrMemTreeGlob.totalAllocBuckets );
	Com_Printf( CON_CHANNEL_PARSERSCRIPT, "********************************\n" );
#line 215
	assert( totalBuckets == (1 << MEMORY_NODE_BITS) - 1 );
}

unsigned int Scr_GetStringUsage( void )
{
	return scrMemTreeGlob.totalAllocBuckets;
}


/*
=============
MT_InitBits
=============
*/
static void MT_InitBits( void )
{
	int i;
	int bits;
	int temp;

	for ( i = 0; i < NUM_BUCKETS; i++ )
	{
		bits = 0;
		for ( temp = i; temp; temp >>= 1 )
		{
			if ( temp & 1 )
				bits++;
		}
		scrMemTreeGlob.numBits[i] = bits;

		for ( bits = 8; i & ( ( 1 << bits ) - 1 ); bits-- )
			;
		scrMemTreeGlob.leftBits[i] = bits;

		bits = 0;
		for ( temp = i; temp; temp >>= 1 )
			bits++;
		scrMemTreeGlob.logBits[i] = bits;
	}
}

/*
=============
MT_GetScore
=============
*/
static int MT_GetScore( int num )
{
	unsigned int low;
	unsigned int high;
	int score;
	int bits;

#line 273
	assert( num );
	num = MEMORY_NODE_COUNT - num;
	assert( num );
	low = ((unsigned char *)&num)[0];
	high = ((unsigned char *)&num)[1];
	score = num - scrMemTreeGlob.numBits[high] - scrMemTreeGlob.numBits[low];
	bits = scrMemTreeGlob.leftBits[low];
	if ( !low )
		bits += scrMemTreeGlob.leftBits[high];
	return ( 1 << bits ) + score;
}

/*
=============
MT_AddMemoryNode
=============
*/
static void MT_AddMemoryNode( int newNode, int size )
{
	unsigned short *parentNode;
	int node;
	int newScore;
	int nodeNum;
	int level;
	int score;

#line 302
	assert( size >= 0 && size <= MEMORY_NODE_BITS );

	parentNode = &scrMemTreeGlob.head[size];
	node = *parentNode;
	if ( node )
	{
		newScore = MT_GetScore( newNode );
		nodeNum = 0;
		level = MEMORY_NODE_COUNT;
		do
		{
#line 315
			assert( newNode != node );
			score = MT_GetScore( node );

			assert( score != newScore );
			if ( score < newScore )
			{
				for ( ;; )
				{

					assert( node == *parentNode );
					assert( node != newNode );
					*parentNode = newNode;
					scrMemTreeGlob.nodes[newNode] = scrMemTreeGlob.nodes[node];
					if ( !node )
						return;

					level >>= 1;

#line 334
					assert( node != nodeNum );
					if ( node < nodeNum )
					{
						parentNode = &scrMemTreeGlob.nodes[newNode].prev;
						nodeNum -= level;
					}
					else
					{
						parentNode = &scrMemTreeGlob.nodes[newNode].next;
						nodeNum += level;
					}
					newNode = node;
					node = *parentNode;
				}
			}

			level >>= 1;

			assert( newNode != nodeNum );
			if ( newNode < nodeNum )
			{
				parentNode = &scrMemTreeGlob.nodes[node].prev;
				nodeNum -= level;
			}
			else
			{
				parentNode = &scrMemTreeGlob.nodes[node].next;
				nodeNum += level;
			}
			node = *parentNode;
		}
		while ( node );
	}

	*parentNode = newNode;
	scrMemTreeGlob.nodes[newNode].prev = 0;
	scrMemTreeGlob.nodes[newNode].next = 0;
}

/*
=============
MT_RemoveMemoryNode
=============
*/
static bool MT_RemoveMemoryNode( int oldNode, int size )
{
	int node;
	unsigned short *parentNode;
	int prevScore;
	int nextScore;
	int nodeNum;
	int level;
	MemoryNode oldNodeValue;
	MemoryNode tempNodeValue;
#line 384
	assert( size >= 0 && size <= MEMORY_NODE_BITS );

	nodeNum = 0;
	level = MEMORY_NODE_COUNT;
	parentNode = &scrMemTreeGlob.head[size];
	for ( node = *parentNode; node; node = *parentNode )
	{
		if ( oldNode == node )
		{
			oldNodeValue = scrMemTreeGlob.nodes[oldNode];
			for ( ;; )
			{
				if ( !oldNodeValue.prev )
				{
					oldNode = oldNodeValue.next;
					*parentNode = oldNode;
					if ( !oldNode )
						return true;
					parentNode = &scrMemTreeGlob.nodes[oldNode].next;
				}
				else if ( !oldNodeValue.next )
				{
					oldNode = oldNodeValue.prev;
					*parentNode = oldNode;
					parentNode = &scrMemTreeGlob.nodes[oldNode].prev;
				}
				else
				{
					prevScore = MT_GetScore( oldNodeValue.prev );
					nextScore = MT_GetScore( oldNodeValue.next );

#line 419
					assert( prevScore != nextScore );
					if ( prevScore < nextScore )
					{
						oldNode = oldNodeValue.next;
						*parentNode = oldNode;
						parentNode = &scrMemTreeGlob.nodes[oldNode].next;
					}
					else
					{
						oldNode = oldNodeValue.prev;
						*parentNode = oldNode;
						parentNode = &scrMemTreeGlob.nodes[oldNode].prev;
					}
				}

				assert( oldNode );
				tempNodeValue = oldNodeValue;
				oldNodeValue = scrMemTreeGlob.nodes[oldNode];
				scrMemTreeGlob.nodes[oldNode] = tempNodeValue;
			}
		}

		if ( oldNode == nodeNum )
			return false;
		level >>= 1;
		if ( oldNode < nodeNum )
		{
			parentNode = &scrMemTreeGlob.nodes[node].prev;
			nodeNum -= level;
		}
		else
		{
			parentNode = &scrMemTreeGlob.nodes[node].next;
			nodeNum += level;
		}
	}
	return false;
}

/*
=============
MT_RemoveHeadMemoryNode
=============
*/
static void MT_RemoveHeadMemoryNode( int size )
{
	int oldNode;
	unsigned short *parentNode;
	int prevScore;
	int nextScore;
	MemoryNode oldNodeValue;
	MemoryNode tempNodeValue;
#line 472
	assert( size >= 0 && size <= MEMORY_NODE_BITS );

	parentNode = &scrMemTreeGlob.head[size];
	oldNode = *parentNode;
	oldNodeValue = scrMemTreeGlob.nodes[oldNode];
	for ( ;; )
	{
		if ( !oldNodeValue.prev )
		{
			oldNode = oldNodeValue.next;
			*parentNode = oldNode;
			if ( !oldNode )
				return;
			parentNode = &scrMemTreeGlob.nodes[oldNode].next;
		}
		else if ( !oldNodeValue.next )
		{
			oldNode = oldNodeValue.prev;
			*parentNode = oldNode;
			parentNode = &scrMemTreeGlob.nodes[oldNode].prev;
		}
		else
		{
			prevScore = MT_GetScore( oldNodeValue.prev );
			nextScore = MT_GetScore( oldNodeValue.next );

#line 501
			assert( prevScore != nextScore );
			if ( prevScore < nextScore )
			{
				oldNode = oldNodeValue.next;
				*parentNode = oldNode;
				parentNode = &scrMemTreeGlob.nodes[oldNode].next;
			}
			else
			{
				oldNode = oldNodeValue.prev;
				*parentNode = oldNode;
				parentNode = &scrMemTreeGlob.nodes[oldNode].prev;
			}
		}

		assert( oldNode );
		tempNodeValue = oldNodeValue;
		oldNodeValue = scrMemTreeGlob.nodes[oldNode];
		scrMemTreeGlob.nodes[oldNode] = tempNodeValue;
	}
}

/*
=============
MT_Init
=============
*/
void MT_Init( void )
{
	int i;

	assert( Sys_IsMainThread() );
	scrMemTreePub.mt_buffer = (char *)scrMemTreeGlob.nodes;
	MT_InitBits();
	for ( i = 0; i <= MEMORY_NODE_BITS; i++ )
		scrMemTreeGlob.head[i] = 0;
	scrMemTreeGlob.nodes[0].prev = 0;
	scrMemTreeGlob.nodes[0].next = 0;
	for ( i = 0; i < MEMORY_NODE_BITS; i++ )
		MT_AddMemoryNode( 1 << i, i );
	scrMemTreeGlob.totalAlloc = 0;
	scrMemTreeGlob.totalAllocBuckets = 0;
	memset( scrMemTreeDebugGlob.mt_usage, 0, sizeof( scrMemTreeDebugGlob.mt_usage ) );
	memset( scrMemTreeDebugGlob.mt_usage_size, 0, sizeof( scrMemTreeDebugGlob.mt_usage_size ) );
}

/*
=============
MT_Error
=============
*/
static void MT_Error( const char *funcName, int numBytes )
{
	Com_Error( ERR_DROP, "%s: failed allocation of %d bytes for script usage", funcName, numBytes );
}

/*
=============
MT_GetSize
=============
*/
static int MT_GetSize( int numBytes )
{
	int numBuckets;
#line 588
	assert( numBytes > 0 );
	if ( numBytes < MEMORY_NODE_COUNT )
	{
		numBuckets = ( numBytes + MT_NODE_SIZE - 1 ) / MT_NODE_SIZE - 1;
		if ( numBuckets <= NUM_BUCKETS - 1 )
			return scrMemTreeGlob.logBits[numBuckets];
		return scrMemTreeGlob.logBits[numBuckets >> 8] + 8;
	}
	MT_Error( "MT_GetSize: max allocation exceeded", numBytes );
	return 0;
}

/*
=============
MT_AllocIndex
=============
*/
unsigned short MT_AllocIndex( int numBytes, int type )
{
	int nodeNum;
	int size;
	int newSize;

	size = MT_GetSize( numBytes );
#line 613
	assert( size >= 0 && size <= MEMORY_NODE_BITS );
#line 618
	assert( Sys_IsMainThread() );
	for ( newSize = size; newSize <= MEMORY_NODE_BITS; newSize++ )
	{
		nodeNum = scrMemTreeGlob.head[newSize];
		if ( !nodeNum )
			continue;
		MT_RemoveHeadMemoryNode( newSize );
		while ( newSize != size )
		{
			newSize--;
			MT_AddMemoryNode( nodeNum + ( 1 << newSize ), newSize );
		}
#line 632
		assertWithInt( nodeNum >= 0 && nodeNum < MEMORY_NODE_COUNT, nodeNum );
		scrMemTreeGlob.totalAlloc++;
		scrMemTreeGlob.totalAllocBuckets += 1 << size;

#line 638
		assert( type );
		assertWithString( !scrMemTreeDebugGlob.mt_usage[nodeNum], MT_NodeInfoString( nodeNum ) );
		assertWithString( !scrMemTreeDebugGlob.mt_usage_size[nodeNum], MT_NodeInfoString( nodeNum ) );
		scrMemTreeDebugGlob.mt_usage[nodeNum] = type;
		scrMemTreeDebugGlob.mt_usage_size[nodeNum] = size;
		return nodeNum;
	}
	MT_Error( "MT_AllocIndex", numBytes );
	return 0;
}

/*
=============
MT_FreeIndex
=============
*/
void MT_FreeIndex( unsigned int nodeNum, int numBytes )
{
	int size;
	int lowBit;

	size = MT_GetSize( numBytes );
#line 675
	assert( size >= 0 && size <= MEMORY_NODE_BITS );
	assert( nodeNum > 0 && nodeNum < MEMORY_NODE_COUNT );
#line 681
	assert( Sys_IsMainThread() );

	scrMemTreeGlob.totalAlloc--;
	scrMemTreeGlob.totalAllocBuckets -= 1 << size;

#line 688
	assert( scrMemTreeDebugGlob.mt_usage[nodeNum] );
	assertWithString( scrMemTreeDebugGlob.mt_usage_size[nodeNum] == size, MT_NodeInfoString( nodeNum ) );
	scrMemTreeDebugGlob.mt_usage[nodeNum] = 0;
	scrMemTreeDebugGlob.mt_usage_size[nodeNum] = 0;

	for ( ;; )
	{

		assert( size <= MEMORY_NODE_BITS );
		lowBit = 1 << size;

		assert( nodeNum == (nodeNum & ~(lowBit - 1)) );
		if ( size == MEMORY_NODE_BITS || !MT_RemoveMemoryNode( nodeNum ^ lowBit, size ) )
			break;
		nodeNum &= ~lowBit;
		size++;
	}
	MT_AddMemoryNode( nodeNum, size );
}


void *MT_Alloc( int numBytes, int type )
{
    return &scrMemTreeGlob.nodes[MT_AllocIndex( numBytes, type )];
}

void MT_Free( void *p, int numBytes )
{
#line 727
    assertWithInt( (MemoryNode *) p - scrMemTreeGlob.nodes >= 0 && (MemoryNode *) p - scrMemTreeGlob.nodes < MEMORY_NODE_COUNT, (MemoryNode *) p - scrMemTreeGlob.nodes );
    MT_FreeIndex( (MemoryNode *) p - scrMemTreeGlob.nodes, numBytes );
}

int MT_Realloc( int oldNumBytes, int newNumBytes )
{
    return MT_GetSize( oldNumBytes ) >= MT_GetSize( newNumBytes );
}
