/**
 * @version v1
 * @summary Multi-module compile-fail check for ImportRetiredFromSyntaxCompileFail.
 * @topic MultiModule
 * @topic CompileFail
 */
/**
 * @begin reject-a
 * @summary Primary multi-module rejection for ImportRetiredFromSyntaxCompileFail.
 * @topic MultiModule
 */
import NonExistent.MissingModule_35;
int32 MM_35_ImportRetiredFro() { return 35; }
/** @end */
/**
 * @begin reject-b
 * @summary Secondary multi-module rejection for ImportRetiredFromSyntaxCompileFail.
 * @topic MultiModule
 */
import "Legacy/QuotedModule_35.as";
int32 MM_35_ImportRetiredFro_B() { return 35; }
/** @end */
