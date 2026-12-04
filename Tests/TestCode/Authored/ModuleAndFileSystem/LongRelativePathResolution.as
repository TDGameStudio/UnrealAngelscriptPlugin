/**
 * @version v1
 * @summary Module and virtual filesystem coverage for LongRelativePathResolution.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for LongRelativePathResolution.
 * @topic ModuleAndFileSystem
 */
int32 MFS_17_LongRelativePa_SectionA(int32 V) { return V + 17; }
bool Run_MFS_17_LongRelativePa_A() { return MFS_17_LongRelativePa_SectionA(5) == 22; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for LongRelativePathResolution.
 * @topic ModuleAndFileSystem
 */
int32 MFS_17_LongRelativePa_SectionB(int32 V) { return V * 2 + 17; }
bool Run_MFS_17_LongRelativePa_B() { return MFS_17_LongRelativePa_SectionB(5) == 27; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for LongRelativePathResolution.
 * @topic ModuleAndFileSystem
 */
struct FMFS_17_LongRelativePa_PathEntry { FString VirtualPath = "/Script/Test/LongRelativePathResolution"; int32 Id = 17; }
bool Run_MFS_17_LongRelativePa_C() { FMFS_17_LongRelativePa_PathEntry E; return E.Id == 17 && E.VirtualPath.Len() > 0; }
/** @end */
