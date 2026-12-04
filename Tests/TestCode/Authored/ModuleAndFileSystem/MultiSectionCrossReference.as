/**
 * @version v1
 * @summary Module and virtual filesystem coverage for MultiSectionCrossReference.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for MultiSectionCrossReference.
 * @topic ModuleAndFileSystem
 */
int32 MFS_2_MultiSectionCr_SectionA(int32 V) { return V + 2; }
bool Run_MFS_2_MultiSectionCr_A() { return MFS_2_MultiSectionCr_SectionA(5) == 7; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for MultiSectionCrossReference.
 * @topic ModuleAndFileSystem
 */
int32 MFS_2_MultiSectionCr_SectionB(int32 V) { return V * 2 + 2; }
bool Run_MFS_2_MultiSectionCr_B() { return MFS_2_MultiSectionCr_SectionB(5) == 12; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for MultiSectionCrossReference.
 * @topic ModuleAndFileSystem
 */
struct FMFS_2_MultiSectionCr_PathEntry { FString VirtualPath = "/Script/Test/MultiSectionCrossReference"; int32 Id = 2; }
bool Run_MFS_2_MultiSectionCr_C() { FMFS_2_MultiSectionCr_PathEntry E; return E.Id == 2 && E.VirtualPath.Len() > 0; }
/** @end */
