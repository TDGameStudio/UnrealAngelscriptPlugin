/**
 * @version v1
 * @summary Module and virtual filesystem coverage for Utf8MultibyteStringLiterals.
 * @topic ModuleAndFileSystem
 */
/**
 * @begin section-a
 * @summary Primary section behavior for Utf8MultibyteStringLiterals.
 * @topic ModuleAndFileSystem
 */
int32 MFS_15_Utf8MultibyteS_SectionA(int32 V) { return V + 15; }
bool Run_MFS_15_Utf8MultibyteS_A() { return MFS_15_Utf8MultibyteS_SectionA(5) == 20; }
/** @end */
/**
 * @begin section-b
 * @summary Secondary section behavior for Utf8MultibyteStringLiterals.
 * @topic ModuleAndFileSystem
 */
int32 MFS_15_Utf8MultibyteS_SectionB(int32 V) { return V * 2 + 15; }
bool Run_MFS_15_Utf8MultibyteS_B() { return MFS_15_Utf8MultibyteS_SectionB(5) == 25; }
/** @end */
/**
 * @begin virtual-path
 * @summary Virtual path metadata check for Utf8MultibyteStringLiterals.
 * @topic ModuleAndFileSystem
 */
struct FMFS_15_Utf8MultibyteS_PathEntry { FString VirtualPath = "/Script/Test/Utf8MultibyteStringLiterals"; int32 Id = 15; }
bool Run_MFS_15_Utf8MultibyteS_C() { FMFS_15_Utf8MultibyteS_PathEntry E; return E.Id == 15 && E.VirtualPath.Len() > 0; }
/** @end */
