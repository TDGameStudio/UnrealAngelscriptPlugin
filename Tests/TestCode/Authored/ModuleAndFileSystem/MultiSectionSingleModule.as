/**
 * @version v1
 * @summary Module and virtual filesystem coverage for MultiSectionSingleModule.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for MultiSectionSingleModule.
 * @topic ModuleAndFileSystem
 */
int32 MFS_1_MultiSectionSi_SectionA(int32 V) { return V + 1; }
bool Run_MFS_1_MultiSectionSi_A() { return MFS_1_MultiSectionSi_SectionA(5) == 6; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for MultiSectionSingleModule.
 * @topic ModuleAndFileSystem
 */
int32 MFS_1_MultiSectionSi_SectionB(int32 V) { return V * 2 + 1; }
bool Run_MFS_1_MultiSectionSi_B() { return MFS_1_MultiSectionSi_SectionB(5) == 11; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for MultiSectionSingleModule.
 * @topic ModuleAndFileSystem
 */
struct FMFS_1_MultiSectionSi_PathEntry { FString VirtualPath = "/Script/Test/MultiSectionSingleModule"; int32 Id = 1; }
bool Run_MFS_1_MultiSectionSi_C() { FMFS_1_MultiSectionSi_PathEntry E; return E.Id == 1 && E.VirtualPath.Len() > 0; }
/** @end */
