/**
 * @version v1
 * @summary Module and virtual filesystem coverage for VirtualRootPluginMount.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for VirtualRootPluginMount.
 * @topic ModuleAndFileSystem
 */
int32 MFS_7_VirtualRootPlu_SectionA(int32 V) { return V + 7; }
bool Run_MFS_7_VirtualRootPlu_A() { return MFS_7_VirtualRootPlu_SectionA(5) == 12; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for VirtualRootPluginMount.
 * @topic ModuleAndFileSystem
 */
int32 MFS_7_VirtualRootPlu_SectionB(int32 V) { return V * 2 + 7; }
bool Run_MFS_7_VirtualRootPlu_B() { return MFS_7_VirtualRootPlu_SectionB(5) == 17; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for VirtualRootPluginMount.
 * @topic ModuleAndFileSystem
 */
struct FMFS_7_VirtualRootPlu_PathEntry { FString VirtualPath = "/Script/Test/VirtualRootPluginMount"; int32 Id = 7; }
bool Run_MFS_7_VirtualRootPlu_C() { FMFS_7_VirtualRootPlu_PathEntry E; return E.Id == 7 && E.VirtualPath.Len() > 0; }
/** @end */
