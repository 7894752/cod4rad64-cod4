/* CoD4 native script memory-tree interface. */
#ifndef SCR_MEMORYTREE_H
#define SCR_MEMORYTREE_H

enum
{
    MT_NODE_SIZE = 12,
    MEMORY_NODE_BITS = 16,
    MEMORY_NODE_COUNT = 1 << MEMORY_NODE_BITS,
    MT_SIZE = MT_NODE_SIZE * MEMORY_NODE_COUNT
};

enum
{
    MT_TYPE_EMPTY,
    MT_TYPE_THREAD,
    MT_TYPE_VECTOR,
    MT_TYPE_ANIM_NOTETRACK,
    MT_TYPE_ANIM_TREE,
    MT_TYPE_SMALL_ANIM_TREE,
    MT_TYPE_EXTERNAL,
    MT_TYPE_TEMP,
    MT_TYPE_SURFACE,
    MT_TYPE_ANIM_PART,
    MT_TYPE_MODEL_PART,
    MT_TYPE_MODEL_PART_MAP,
    MT_TYPE_MODEL_DUPLICATE_PARTS,
    MT_TYPE_MODEL_LIST,
    MT_TYPE_SCRIPT_PARSE,
    MT_TYPE_SCRIPT_STRING,
    MT_TYPE_CLASS,
    MT_TYPE_TAG_INFO,
    MT_TYPE_ANIMSCRIPTED,
    MT_TYPE_CONFIG_STRING,
    MT_TYPE_DEBUGGER_STRING,
    MT_TYPE_GENERIC,
    MT_TYPE_COUNT
};

struct scrMemTreePub_t
{
    char *mt_buffer;
};

extern scrMemTreePub_t scrMemTreePub;

void MT_Init( void );
void MT_DumpTree( void );
unsigned int Scr_GetStringUsage( void );
unsigned short MT_AllocIndex( int numBytes, int type );
void MT_FreeIndex( unsigned int nodeNum, int numBytes );
void *MT_Alloc( int numBytes, int type );
void MT_Free( void *p, int numBytes );
int MT_Realloc( int oldNumBytes, int newNumBytes );

#endif
