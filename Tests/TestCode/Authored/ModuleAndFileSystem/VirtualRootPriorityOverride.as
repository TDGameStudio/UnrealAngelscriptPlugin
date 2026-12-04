/**
 * @version v1
 * @summary Module and virtual filesystem coverage for VirtualRootPriorityOverride.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for VirtualRootPriorityOverride.
 * @topic ModuleAndFileSystem
 */
int32 MFS_9_VirtualRootPri_SectionA(int32 V) { return V + 9; }
bool Run_MFS_9_VirtualRootPri_A() { return MFS_9_VirtualRootPri_SectionA(5) == 14; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for VirtualRootPriorityOverride.
 * @topic ModuleAndFileSystem
 */
int32 MFS_9_VirtualRootPri_SectionB(int32 V) { return V * 2 + 9; }
bool Run_MFS_9_VirtualRootPri_B() { return MFS_9_VirtualRootPri_SectionB(5) == 19; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for VirtualRootPriorityOverride.
 * @topic ModuleAndFileSystem
 */
struct FMFS_9_VirtualRootPri_PathEntry { FString VirtualPath = "/Script/Test/VirtualRootPriorityOverride"; int32 Id = 9; }
bool Run_MFS_9_VirtualRootPri_C() { FMFS_9_VirtualRootPri_PathEntry E; return E.Id == 9 && E.VirtualPath.Len() > 0; }
/** @end */
