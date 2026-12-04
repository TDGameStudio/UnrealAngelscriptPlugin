/**
 * @version v1
 * @summary Module and virtual filesystem coverage for MultiSectionRemoveOne.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for MultiSectionRemoveOne.
 * @topic ModuleAndFileSystem
 */
int32 MFS_4_MultiSectionRe_SectionA(int32 V) { return V + 4; }
bool Run_MFS_4_MultiSectionRe_A() { return MFS_4_MultiSectionRe_SectionA(5) == 9; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for MultiSectionRemoveOne.
 * @topic ModuleAndFileSystem
 */
int32 MFS_4_MultiSectionRe_SectionB(int32 V) { return V * 2 + 4; }
bool Run_MFS_4_MultiSectionRe_B() { return MFS_4_MultiSectionRe_SectionB(5) == 14; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for MultiSectionRemoveOne.
 * @topic ModuleAndFileSystem
 */
struct FMFS_4_MultiSectionRe_PathEntry { FString VirtualPath = "/Script/Test/MultiSectionRemoveOne"; int32 Id = 4; }
bool Run_MFS_4_MultiSectionRe_C() { FMFS_4_MultiSectionRe_PathEntry E; return E.Id == 4 && E.VirtualPath.Len() > 0; }
/** @end */
