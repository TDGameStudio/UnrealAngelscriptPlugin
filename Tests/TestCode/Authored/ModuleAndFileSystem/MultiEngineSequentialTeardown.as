/**
 * @version v1
 * @summary Module and virtual filesystem coverage for MultiEngineSequentialTeardown.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for MultiEngineSequentialTeardown.
 * @topic ModuleAndFileSystem
 */
int32 MFS_13_MultiEngineSeq_SectionA(int32 V) { return V + 13; }
bool Run_MFS_13_MultiEngineSeq_A() { return MFS_13_MultiEngineSeq_SectionA(5) == 18; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for MultiEngineSequentialTeardown.
 * @topic ModuleAndFileSystem
 */
int32 MFS_13_MultiEngineSeq_SectionB(int32 V) { return V * 2 + 13; }
bool Run_MFS_13_MultiEngineSeq_B() { return MFS_13_MultiEngineSeq_SectionB(5) == 23; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for MultiEngineSequentialTeardown.
 * @topic ModuleAndFileSystem
 */
struct FMFS_13_MultiEngineSeq_PathEntry { FString VirtualPath = "/Script/Test/MultiEngineSequentialTeardown"; int32 Id = 13; }
bool Run_MFS_13_MultiEngineSeq_C() { FMFS_13_MultiEngineSeq_PathEntry E; return E.Id == 13 && E.VirtualPath.Len() > 0; }
/** @end */
