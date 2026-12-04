/**
 * @version v1
 * @summary Module and virtual filesystem coverage for AtomicMultiModuleRollback.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for AtomicMultiModuleRollback.
 * @topic ModuleAndFileSystem
 */
int32 MFS_6_AtomicMultiMod_SectionA(int32 V) { return V + 6; }
bool Run_MFS_6_AtomicMultiMod_A() { return MFS_6_AtomicMultiMod_SectionA(5) == 11; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for AtomicMultiModuleRollback.
 * @topic ModuleAndFileSystem
 */
int32 MFS_6_AtomicMultiMod_SectionB(int32 V) { return V * 2 + 6; }
bool Run_MFS_6_AtomicMultiMod_B() { return MFS_6_AtomicMultiMod_SectionB(5) == 16; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for AtomicMultiModuleRollback.
 * @topic ModuleAndFileSystem
 */
struct FMFS_6_AtomicMultiMod_PathEntry { FString VirtualPath = "/Script/Test/AtomicMultiModuleRollback"; int32 Id = 6; }
bool Run_MFS_6_AtomicMultiMod_C() { FMFS_6_AtomicMultiMod_PathEntry E; return E.Id == 6 && E.VirtualPath.Len() > 0; }
/** @end */
