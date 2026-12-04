/**
 * @version v1
 * @summary Module and virtual filesystem coverage for VirtualRootGameMount.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for VirtualRootGameMount.
 * @topic ModuleAndFileSystem
 */
int32 MFS_8_VirtualRootGam_SectionA(int32 V) { return V + 8; }
bool Run_MFS_8_VirtualRootGam_A() { return MFS_8_VirtualRootGam_SectionA(5) == 13; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for VirtualRootGameMount.
 * @topic ModuleAndFileSystem
 */
int32 MFS_8_VirtualRootGam_SectionB(int32 V) { return V * 2 + 8; }
bool Run_MFS_8_VirtualRootGam_B() { return MFS_8_VirtualRootGam_SectionB(5) == 18; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for VirtualRootGameMount.
 * @topic ModuleAndFileSystem
 */
struct FMFS_8_VirtualRootGam_PathEntry { FString VirtualPath = "/Script/Test/VirtualRootGameMount"; int32 Id = 8; }
bool Run_MFS_8_VirtualRootGam_C() { FMFS_8_VirtualRootGam_PathEntry E; return E.Id == 8 && E.VirtualPath.Len() > 0; }
/** @end */
