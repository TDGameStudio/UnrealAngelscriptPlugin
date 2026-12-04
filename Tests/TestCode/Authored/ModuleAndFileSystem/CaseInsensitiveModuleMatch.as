/**
 * @version v1
 * @summary Module and virtual filesystem coverage for CaseInsensitiveModuleMatch.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for CaseInsensitiveModuleMatch.
 * @topic ModuleAndFileSystem
 */
int32 MFS_18_CaseInsensitiv_SectionA(int32 V) { return V + 18; }
bool Run_MFS_18_CaseInsensitiv_A() { return MFS_18_CaseInsensitiv_SectionA(5) == 23; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for CaseInsensitiveModuleMatch.
 * @topic ModuleAndFileSystem
 */
int32 MFS_18_CaseInsensitiv_SectionB(int32 V) { return V * 2 + 18; }
bool Run_MFS_18_CaseInsensitiv_B() { return MFS_18_CaseInsensitiv_SectionB(5) == 28; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for CaseInsensitiveModuleMatch.
 * @topic ModuleAndFileSystem
 */
struct FMFS_18_CaseInsensitiv_PathEntry { FString VirtualPath = "/Script/Test/CaseInsensitiveModuleMatch"; int32 Id = 18; }
bool Run_MFS_18_CaseInsensitiv_C() { FMFS_18_CaseInsensitiv_PathEntry E; return E.Id == 18 && E.VirtualPath.Len() > 0; }
/** @end */
