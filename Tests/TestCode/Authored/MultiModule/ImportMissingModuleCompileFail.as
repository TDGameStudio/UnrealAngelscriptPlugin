/**
 * @version v1
 * @summary Multi-module compile-fail check for ImportMissingModuleCompileFail.
 * @topic MultiModule
 * @topic CompileFail
 */
/**
 * @begin reject-a
 * @summary Primary multi-module rejection for ImportMissingModuleCompileFail.
 * @topic MultiModule
 */
import NonExistent.MissingModule_34;
int32 MM_34_ImportMissingMod() { return 34; }
/** @end */
/**
 * @begin reject-b
 * @summary Secondary multi-module rejection for ImportMissingModuleCompileFail.
 * @topic MultiModule
 */
import "Legacy/QuotedModule_34.as";
int32 MM_34_ImportMissingMod_B() { return 34; }
/** @end */
