/**
 * @summary Typedef handle aliases that do not compile.
 * @topic Language, Typedef, CoreTest, CompileFail
 */

/**
 * @begin invalid-handle-alias-of-unknown-class
 * @summary A handle typedef requires the class type to exist.
 * @topic Negative
 */
typedef AMissing@ HolderRef;
/** @end */
