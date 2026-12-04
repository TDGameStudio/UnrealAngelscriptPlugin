/**
 * @version v1
 * @summary Multi-module compile-fail check for ImportCyclicRejectCompileFail.
 * @topic MultiModule
 * @topic CompileFail
 */
/**
 * @begin reject-a
 * @summary Primary multi-module rejection for ImportCyclicRejectCompileFail.
 * @topic MultiModule
 */
import NonExistent.MissingModule_33;
int32 MM_33_ImportCyclicReje() { return 33; }
/** @end */
/**
 * @begin reject-b
 * @summary Secondary multi-module rejection for ImportCyclicRejectCompileFail.
 * @topic MultiModule
 */
import "Legacy/QuotedModule_33.as";
int32 MM_33_ImportCyclicReje_B() { return 33; }
/** @end */
