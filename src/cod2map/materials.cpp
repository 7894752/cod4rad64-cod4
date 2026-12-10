/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
#include "../common/q_shared.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../cod2rad/cmdline.h"
#include "materials.h"
#include "../common/bspfile.h"
extern "C" {
int FS_ReadFile( const char *, void ** );
void FS_FreeFile( void * );
}
#include <ctype.h>


int s_mtlCount, s_techSetCount;
static LoadedMaterial s_materials[4096];
static LoadedTechSet s_techSet[4096];

struct MaterialTechniqueVariant
{
	const char *techniqueSetName;
	const char *prefix;
	const char *prefixPattern;
	const char *variant;
};
static const char *MtlRaw_FindTechnique(const char *text, const char *type);
static unsigned MtlRaw_GetPrepassType(const LoadedMaterial *material);
int MtlRaw_CompareNames(const void *left, const void *right);
static const char *MtlRaw_GetShaderName(const char *text, const char *type);
static bool MtlRaw_GetTechniqueName(const char *text, const char *type, char name[MAX_QPATH]);
static unsigned MtlRaw_GetDefaultPrepassType(const char *text);
static LoadedMaterial *MtlRaw_FindExisting(const char *name, unsigned platform);
static void MtlRaw_SetRefShaderNames(LoadedTechSet *techSet, const char *text, const char *type);
static void MtlRaw_LoadTechniqueSetInfo(LoadedTechSet *techSet, unsigned platform);
bool MtlRaw_Less(const LoadedMaterial &a, const LoadedMaterial &b);
static const LoadedTechSet *MtlRaw_GetTechniqueSetInfo(const char *name, unsigned platform);
struct MaterialTextureDefRaw
{
	int nameOffset;
	byte samplerState;
	byte semantic;
	int imageNameOffset;
};

#define TECHNIQUE_VARIANT(key) {"l_sm_" key, "l_sm_", "l_[hsm|sm]_", key}
#define TECHNIQUE_FAMILY(prefix, entry)                                              \
	entry(prefix), entry(prefix "d0"), entry(prefix "d0n0"), entry(prefix "d0n0s0"), \
	    entry(prefix "d0s0"), entry(prefix "n0"), entry(prefix "n0s0"), entry(prefix "s0")
static const MaterialTechniqueVariant materialTechniqueVariants[] = {
	TECHNIQUE_FAMILY("a0c0", TECHNIQUE_VARIANT),
	TECHNIQUE_FAMILY("b0c0", TECHNIQUE_VARIANT),
	TECHNIQUE_FAMILY("r0c0", TECHNIQUE_VARIANT),
	TECHNIQUE_FAMILY("t0c0", TECHNIQUE_VARIANT),
	{"unlit_multiply", 0, 0, "m0c0"}};
#undef TECHNIQUE_FAMILY
#undef TECHNIQUE_VARIANT
#include <algorithm>
#include <new>

/*
=============
PrintMaterialLayers
=============
*/
/* Dead-code reconstruction (not original source): PrintMaterialLayers. Prints constituent shader
   layers of a composite '*' material name for PrintMaterialList. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
static void PrintMaterialLayers(const char *mtlName)
{
#line 38 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
	assertWithString( mtlName[0] == '*' && isdigit( mtlName[1] ), mtlName );
	const char *nameIter = mtlName + 1;
	for (;;)
	{
		int index = 0;
		do
		{
			index = index * 10 + *nameIter++ - '0';
		} while (isdigit(*nameIter));
		printf("        %s\n", dshaders[index].material);
		if (*nameIter == 'n')
			++nameIter;
		if (!*nameIter)
			return;
#line 57 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
		iassert( *nameIter == '_' );
		++nameIter;
	}
}
/*
=============
MtlRaw_CompareNames
=============
*/
int MtlRaw_CompareNames(const void *left, const void *right)
{
	const char *a = *(const char *const *)left;
	const char *b = *(const char *const *)right;
	if (a[0] == '*')
	{
		if (b[0] != '*')
			return 1;
	}
	else if (b[0] == '*')
		return -1;
	return stricmp(a, b);
}
/*
=============
PrintMaterialList
=============
*/
/* Dead-code reconstruction (not original source): PrintMaterialList. Sorts and prints loaded BSP
   shader names and composite material layers. The shipped binary contains an unreferenced copy of
   this function; its original name is not known. */
void PrintMaterialList()
{
	const dmaterial_t *table = dshaders;
	const char *names[sizeof(dshaders) / sizeof(dmaterial_t)];
	for (int i = 0; i < numShaders; ++i)
		names[i] = table[i].material;
	qsort(names, numShaders, sizeof(*names), MtlRaw_CompareNames);
	printf("\n\nMaterial list:\n");
	for (int i = 0; i < numShaders; ++i)
	{
		printf("%4i: %s\n", i + 1, names[i]);
		if (names[i][0] == '*')
			PrintMaterialLayers(names[i]);
	}
}
/*
=============
MtlRaw_GetPrepassType
=============
*/
/* Dead-code reconstruction (not original source): MtlRaw_GetPrepassType. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 527
static unsigned MtlRaw_GetPrepassType(const LoadedMaterial *material)
{
	if (!(material->material->refStateBits[1] & 0x30))
		return 3;
	return material->techSet->defaultPrepassType;
}
/*
=============
MtlRaw_Less
=============
*/
bool MtlRaw_Less(const LoadedMaterial &a, const LoadedMaterial &b)
{
	const LoadedTechSet *techSet[2] = {a.techSet, b.techSet};
	if (a.material == b.material)
		return false;
	if (techSet[0]->hasLit != techSet[1]->hasLit)
		return techSet[0]->hasLit;
	bool hasLightmap[2] = {(a.material->info.gameFlags & 2) != 0, (b.material->info.gameFlags & 2) != 0};
	int comparison;
	if (techSet[1]->hasLit)
	{
#line 138 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
		iassert(!techSet[0]->hasEmissiveTechnique);
#line 139 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
		iassert(!techSet[1]->hasEmissiveTechnique);
		comparison = a.material->info.sortKey - b.material->info.sortKey;
		if (comparison)
			return comparison < 0;
		if (hasLightmap[0] != hasLightmap[1])
			return hasLightmap[0];
	}
	else
	{
#line 151 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
		iassert(!hasLightmap[0]);
#line 152 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
		iassert(!hasLightmap[1]);
		if (techSet[0]->hasEmissiveTechnique != techSet[1]->hasEmissiveTechnique)
			return techSet[0]->hasEmissiveTechnique;
		comparison = a.material->info.sortKey - b.material->info.sortKey;
		if (comparison)
			return comparison < 0;
	}
	unsigned prepassType[2] = {MtlRaw_GetPrepassType(&a), MtlRaw_GetPrepassType(&b)};
	if (prepassType[0] != prepassType[1])
		return prepassType[0] < prepassType[1];
	if (techSet[0] != techSet[1])
	{
		comparison = strcmp(techSet[0]->pixelShaderName, techSet[1]->pixelShaderName);
		if (comparison)
			return comparison < 0;
		comparison = strcmp(techSet[0]->vertexShaderName, techSet[1]->vertexShaderName);
		if (comparison)
			return comparison < 0;
		const char *techniqueName[2] = {(const char *)a.material + a.material->techniqueSetNameOffset,
		                                 (const char *)b.material + b.material->techniqueSetNameOffset};
		comparison = strcmp(techniqueName[0], techniqueName[1]);
#line 181 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
		iassert(comparison);
		return comparison < 0;
	}
	else
	{
		const char *materialName[2] = {(const char *)a.material + a.material->info.nameOffset, (const char *)b.material + b.material->info.nameOffset};
		comparison = strcmp(materialName[0], materialName[1]);
#line 188 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
		iassert(comparison);
		return comparison < 0;
	}
}
/* Dead-code reconstruction (not original source): MtlRaw_ComesBefore. Reports whether raw material a
   precedes b in the sorted s_materials table. The shipped binary contains an unreferenced copy of
   this function; its original name is not known. */
bool MtlRaw_ComesBefore(const MaterialRaw *a, const MaterialRaw *b)
{
	for (int i = 0; i < s_mtlCount; ++i)
	{
		if (s_materials[i].material == a)
			return true;
		if (s_materials[i].material == b)
			return false;
	}
#line 211 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
	sanityCheckFail("inconceivable");
	return false;
}
/* Dead-code reconstruction (not original source): MtlRaw_GetSortIndex. Returns the index of a raw
   material in the sorted s_materials table. The shipped binary contains an unreferenced copy of
   this function; its original name is not known. */
int MtlRaw_GetSortIndex(const MaterialRaw *mtl)
{
	for (int i = 0; i < s_mtlCount; ++i)
	{
		if (s_materials[i].material == mtl)
			return i;
	}
#line 226 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
	sanityCheckFail("inconceivable");
	return 0x7fffffff;
}
/*
=============
MtlRaw_FindExisting
=============
*/
static LoadedMaterial *MtlRaw_FindExisting(const char *name, unsigned platform)
{
	for (int index = 0; index < s_mtlCount; ++index)
		if (s_materials[index].platform == platform && !strcmp(name, (const char *)s_materials[index].material + s_materials[index].material->info.nameOffset))
			return &s_materials[index];
	return 0;
}
/*
=============
MaterialTextureImage
=============
*/
/* Dead-code reconstruction (not original source): MaterialTextureImage. Looks up a texture image name
   by semantic key inside a raw material definition. The shipped binary contains an unreferenced
   copy of this function; its original name is not known. */
static const char *MaterialTextureImage(const MaterialRaw *raw, const char *name)
{
	const char *base = (const char *)raw;
	const MaterialTextureDefRaw *table = (const MaterialTextureDefRaw *)(base + raw->textureTableOffset);
	for (int i = 0; i < raw->textureCount; ++i)
	{
		if (!strcmp(base + table[i].nameOffset, name))
			return base + table[i].imageNameOffset;
	}
	return 0;
}
/*
=============
MaterialHasDetailMap
=============
*/
/* Dead-code reconstruction (not original source): MaterialHasDetailMap. Tests whether a raw material defines a detailMap texture entry.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
bool MaterialHasDetailMap(const MaterialRaw *raw)
{
	return MaterialTextureImage(raw, "detailMap") != 0;
}
/*
=============
MaterialHasNormalMap
=============
*/
/* Dead-code reconstruction (not original source): MaterialHasNormalMap. Tests whether a raw material defines a non-identity normalMap texture entry.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
bool MaterialHasNormalMap(const MaterialRaw *raw)
{
	const char *name = MaterialTextureImage(raw, "normalMap");
	return name && strcmp(name, "$identitynormalmap") != 0;
}
/*
=============
MaterialHasSpecularMap
=============
*/
/* Dead-code reconstruction (not original source): MaterialHasSpecularMap. Tests whether a raw material defines a specularMap texture entry.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
bool MaterialHasSpecularMap(const MaterialRaw *raw)
{
	return MaterialTextureImage(raw, "specularMap") != 0;
}
/*
=============
MtlRaw_FindTechnique
=============
*/
/* Dead-code reconstruction (not original source): MtlRaw_FindTechnique. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 539
static const char *MtlRaw_FindTechnique(const char *text, const char *type)
{
	return strstr(text, type);
}
/*
=============
MtlRaw_GetTechniqueName
=============
*/
static bool MtlRaw_GetTechniqueName(const char *text, const char *type, char name[MAX_QPATH])
{
	const char *beginOfName = MtlRaw_FindTechnique(text, type);
	if (!beginOfName)
		return false;
	const char *endOfName = strchr(beginOfName, ';');
#line 304 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
	iassert(endOfName);
	beginOfName = endOfName;
	while (isalnum(beginOfName[-1]) || beginOfName[-1] == '_')
		--beginOfName;
	unsigned int nameLen = endOfName - beginOfName;
	memcpy(name, beginOfName, nameLen);
	name[nameLen] = '\0';
	return true;
}
/*
=============
MtlRaw_GetShaderName
=============
*/
static const char *MtlRaw_GetShaderName(const char *text, const char *type)
{
	char name[MAX_QPATH];
	const char *found = strstr(text, type);
	if (!found)
		return "";
	const char *quote = strchr(found, '"');
	if (!quote)
		return "";
	const char *begin = quote + 1;
	const char *end = strchr(begin, '"');
	if (!end)
		return "";
	int rawLen = end - begin;
	unsigned int length = rawLen <= 63 ? rawLen : 63;
	memcpy(name, begin, length);
	name[length] = 0;
	return strdup(name);
}
/*
=============
MtlRaw_SetRefShaderNames
=============
*/
static void MtlRaw_SetRefShaderNames(LoadedTechSet *techSet, const char *text, const char *type)
{
	char name[MAX_QPATH], filename[1024];
	char *technique;
	MtlRaw_GetTechniqueName(text, type, name);
	sprintf(filename, "techniques/%s.tech", name);
	if (FS_ReadFile(filename, (void **)&technique) < 0)
	{
		techSet->pixelShaderName = "";
		techSet->vertexShaderName = "";
		return;
	}
	techSet->pixelShaderName = MtlRaw_GetShaderName(technique, "pixelShader");
	techSet->vertexShaderName = MtlRaw_GetShaderName(technique, "vertexShader");
	FS_FreeFile(technique);
}
/*
=============
MtlRaw_GetDefaultPrepassType
=============
*/
static unsigned MtlRaw_GetDefaultPrepassType(const char *text)
{
	char depthName[MAX_QPATH];
	if (!MtlRaw_GetTechniqueName(text, "\"depth prepass\":", depthName))
	{
		char floatZName[MAX_QPATH];
		if (MtlRaw_GetTechniqueName(text, "build floatz", floatZName))
			return 2;
		return 3;
	}
	if (!strcmp(depthName, "zprepass"))
		return 0;
	return 1;
}
static const char *techsetPrefixes[5] = {"", "m_", "mc_", "w_", "wc_"};
/*
=============
MtlRaw_LoadTechniqueSetInfo
=============
*/
static void MtlRaw_LoadTechniqueSetInfo(LoadedTechSet *techSet, unsigned platform)
{
	char filename[1024];
	char *text;
	Com_sprintf(filename, 1024, "techsets/%s%s.techset", techsetPrefixes[platform], techSet->name);
	if (FS_ReadFile(filename, (void **)&text) < 0)
	{
		techSet->hasShadowMap = false;
		techSet->hasLit = false;
		techSet->hasEmissiveTechnique = false;
		techSet->defaultPrepassType = 3;
		techSet->pixelShaderName = "";
		techSet->vertexShaderName = "";
		return;
	}
#line 414 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
	iassert(!strchr( text, '/' ));
	techSet->hasShadowMap = MtlRaw_FindTechnique(text, "\"build shadowmap depth\":") != 0;
	techSet->hasLit = MtlRaw_FindTechnique(text, "\"lit\":") != 0;
	techSet->hasEmissiveTechnique = MtlRaw_FindTechnique(text, "\"emissive\":") != 0;
	techSet->defaultPrepassType = MtlRaw_GetDefaultPrepassType(text);
	if (techSet->hasLit)
	{
		MtlRaw_SetRefShaderNames(techSet, text, "\"lit\":");
	}
	else if (techSet->hasEmissiveTechnique)
	{
		MtlRaw_SetRefShaderNames(techSet, text, "\"emissive\":");
	}
	else
	{
		techSet->pixelShaderName = "";
		techSet->vertexShaderName = "";
	}
	FS_FreeFile(text);
}
/*
=============
MtlRaw_GetTechniqueSetInfo
=============
*/
static const LoadedTechSet *MtlRaw_GetTechniqueSetInfo(const char *name, unsigned platform)
{
	for (int index = 0; index < s_techSetCount; ++index)
		if (s_techSet[index].platform == platform && !strcmp(name, s_techSet[index].name))
			return &s_techSet[index];
	LoadedTechSet *techSet = &s_techSet[s_techSetCount];
	techSet->name = name;
	++s_techSetCount;
	techSet->platform = platform;
	MtlRaw_LoadTechniqueSetInfo(techSet, platform);
	return techSet;
}
/*
=============
MtlRaw_Register
=============
*/
const LoadedMaterial *MtlRaw_Register(const char *name, unsigned platform)
{
	LoadedMaterial *material = MtlRaw_FindExisting(name, platform);
	if (material)
		return material;
	bool isDefault = strcmp(name, "$default") == 0;
	char filename[1024];
	MaterialRaw *raw;
	sprintf(filename, "materials/%s", name);
	int length = FS_ReadFile(filename, (void **)&raw);
	if (length < 0)
	{
		if (isDefault)
			Error("Cannot find material '$default'");
		printf("Material '%s' is missing\n", name);
		return MtlRaw_Register("$default", platform);
	}
	if ((unsigned)length < sizeof(MaterialRaw))
	{
		if (isDefault)
			Error("Material '$default' is corrupt");
		printf("Material '%s' is corrupt\n", name);
		return MtlRaw_Register("$default", platform);
	}
	material = &s_materials[s_mtlCount];
	material->material = raw;
	material->platform = platform;
	const char *techSetName = (const char *)raw + raw->techniqueSetNameOffset;
	material->techSet = MtlRaw_GetTechniqueSetInfo(techSetName, platform);
	++s_mtlCount;
	return material;
}
/* Dead-code reconstruction (not original source): MtlRaw_HasAlphaBlend. Tests whether refStateBits[1]
   enables alpha-blend bits (0x30). The shipped binary contains an unreferenced copy of this
   function; its original name is not known. */
static bool MtlRaw_HasAlphaBlend(const MaterialRaw *mtl)
{
	return (mtl->refStateBits[1] & 0x30) != 0;
}
/* Dead-code reconstruction (not original source): MtlRaw_CastsShadow. Reports whether an opaque raw
   material's techset casts shadows. The shipped binary contains an unreferenced copy of this
   function; its original name is not known. */
bool MtlRaw_CastsShadow(const MaterialRaw *mtl)
{
	if (mtl->info.surfaceFlags & 4)
		return false;
	if (MtlRaw_HasAlphaBlend(mtl))
		return false;
	for (int i = 0; i < s_mtlCount; ++i)
	{
		if (s_materials[i].material == mtl)
			return s_materials[i].techSet->hasShadowMap;
	}
#line 532 "C:\\trees\\cod3\\cod3src\\cod2map\\materials.cpp"
	sanityCheckFail("inconceivable");
	return false;
}
/* Dead-code reconstruction (not original source): MtlRaw_HasLightmap. Tests toolFlags and surfaceFlags
   to determine whether a raw material uses lightmaps. The shipped binary contains an unreferenced
   copy of this function; its original name is not known. */
bool MtlRaw_HasLightmap(const MaterialRaw *mtl)
{
	if (mtl->info.toolFlags & 0x2000)
		return true;
	if ((mtl->info.toolFlags & MATERIAL_TOOLFLAG_ALPHA_TEST_MASK) != MATERIAL_TOOLFLAG_ALPHA_TEST_DISABLE)
		return false;
	return (mtl->info.surfaceFlags & 0x40000) ? false : true;
}
/*
=============
MtlRaw_Sort
=============
*/
/* Dead-code reconstruction (not original source): MtlRaw_Sort. Sorts the loaded material array via
   std::sort and MtlRaw_Less for the unused standalone material sorter. Its original name is not
   known. */
void MtlRaw_Sort()
{
	std::sort(s_materials, s_materials + s_mtlCount, MtlRaw_Less);
}

float defaultSubdivisions = 0.0f;
