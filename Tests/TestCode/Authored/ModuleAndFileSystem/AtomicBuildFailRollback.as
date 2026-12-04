/**
 * @version v1
 * @summary Module and virtual filesystem coverage for AtomicBuildFailRollback.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for AtomicBuildFailRollback.
 * @topic ModuleAndFileSystem
 */
int32 MFS_5_AtomicBuildFai_SectionA(int32 V) { return V + 5; }
bool Run_MFS_5_AtomicBuildFai_A() { return MFS_5_AtomicBuildFai_SectionA(5) == 10; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for AtomicBuildFailRollback.
 * @topic ModuleAndFileSystem
 */
int32 MFS_5_AtomicBuildFai_SectionB(int32 V) { return V * 2 + 5; }
bool Run_MFS_5_AtomicBuildFai_B() { return MFS_5_AtomicBuildFai_SectionB(5) == 15; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for AtomicBuildFailRollback.
 * @topic ModuleAndFileSystem
 */
struct FMFS_5_AtomicBuildFai_PathEntry { FString VirtualPath = "/Script/Test/AtomicBuildFailRollback"; int32 Id = 5; }
bool Run_MFS_5_AtomicBuildFai_C() { FMFS_5_AtomicBuildFai_PathEntry E; return E.Id == 5 && E.VirtualPath.Len() > 0; }
/** @end */
