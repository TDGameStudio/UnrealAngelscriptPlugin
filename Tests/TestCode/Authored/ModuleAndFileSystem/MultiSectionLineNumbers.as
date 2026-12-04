/**
 * @version v1
 * @summary Module and virtual filesystem coverage for MultiSectionLineNumbers.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for MultiSectionLineNumbers.
 * @topic ModuleAndFileSystem
 */
int32 MFS_3_MultiSectionLi_SectionA(int32 V) { return V + 3; }
bool Run_MFS_3_MultiSectionLi_A() { return MFS_3_MultiSectionLi_SectionA(5) == 8; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for MultiSectionLineNumbers.
 * @topic ModuleAndFileSystem
 */
int32 MFS_3_MultiSectionLi_SectionB(int32 V) { return V * 2 + 3; }
bool Run_MFS_3_MultiSectionLi_B() { return MFS_3_MultiSectionLi_SectionB(5) == 13; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for MultiSectionLineNumbers.
 * @topic ModuleAndFileSystem
 */
struct FMFS_3_MultiSectionLi_PathEntry { FString VirtualPath = "/Script/Test/MultiSectionLineNumbers"; int32 Id = 3; }
bool Run_MFS_3_MultiSectionLi_C() { FMFS_3_MultiSectionLi_PathEntry E; return E.Id == 3 && E.VirtualPath.Len() > 0; }
/** @end */
