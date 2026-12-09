/**
 * @summary Negative declaration diagnostics for removed keywords and malformed DECLARE_* delegate forms.
 * @topic Language, Delegate, CoreHost, CompileFail
 */

/**
 * @begin removed-delegate-keyword-CompileFail
 * @summary Legacy delegate keyword is rejected.
 */
delegate int FRemovedDelegate();
/** @end */

/**
 * @begin removed-event-keyword-CompileFail
 * @summary Legacy event keyword is rejected.
 */
event void FRemovedEvent(int Value);
/** @end */

/**
 * @begin unsupported-declare-event-CompileFail
 * @summary DECLARE_EVENT family is unsupported.
 */
class FOwnerClass {}
DECLARE_EVENT(FOwnerClass, FUnsupportedOwnerEvent);
/** @end */

/**
 * @begin multicast-retval-CompileFail
 * @summary Multicast delegate cannot have a return value.
 */
DECLARE_MULTICAST_DELEGATE_RetVal(int, FBadMulticastRetVal);
/** @end */

/**
 * @begin dynamic-multicast-retval-CompileFail
 * @summary Dynamic multicast delegate cannot have a return value.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_RetVal_OneParam(int, FBadDynMulticastRetVal, int, Value);
/** @end */

/**
 * @begin arity-ten-unsupported-CompileFail
 * @summary Arity above nine parameters is unsupported.
 */
DECLARE_DELEGATE_TenParams(FTooManyParams, int, int, int, int, int, int, int, int, int, int);
/** @end */

/**
 * @begin arity-mismatch-too-few-CompileFail
 * @summary OneParam macro with zero parameter types is rejected.
 */
DECLARE_DELEGATE_OneParam(FMissingParamType);
/** @end */

/**
 * @begin arity-mismatch-too-many-CompileFail
 * @summary OneParam macro with two parameter types is rejected.
 */
DECLARE_DELEGATE_OneParam(FExtraParamType, int, float);
/** @end */
