/**
 * @version v1
 * @summary Negative declaration diagnostics for removed keywords and malformed DECLARE_* delegate forms.
 * @topic Language
 * @topic Delegate
 *
 * removed-delegate-keyword-CompileFail       // Legacy delegate keyword is rejected.
 * removed-event-keyword-CompileFail          // Legacy event keyword is rejected.
 * unsupported-declare-event-CompileFail      // DECLARE_EVENT family is unsupported.
 * multicast-retval-CompileFail               // Multicast delegate cannot have a return value.
 * dynamic-multicast-retval-CompileFail       // Dynamic multicast delegate cannot have a return value.
 * arity-ten-unsupported-CompileFail          // Arity above nine parameters is unsupported.
 * arity-mismatch-too-few-CompileFail         // OneParam macro with zero parameter types is rejected.
 * arity-mismatch-too-many-CompileFail        // OneParam macro with two parameter types is rejected.
 */
/**
 * @begin removed-delegate-keyword-CompileFail
 * @summary Legacy delegate keyword is rejected.
 * @topic Delegate
 */
delegate int FRemovedDelegate();
/** @end */
/**
 * @begin removed-event-keyword-CompileFail
 * @summary Legacy event keyword is rejected.
 * @topic Delegate
 */
event void FRemovedEvent(int Value);
/** @end */
/**
 * @begin unsupported-declare-event-CompileFail
 * @summary DECLARE_EVENT family is unsupported.
 * @topic Delegate
 */
class FOwnerClass {}
DECLARE_EVENT(FOwnerClass, FUnsupportedOwnerEvent);
/** @end */
/**
 * @begin multicast-retval-CompileFail
 * @summary Multicast delegate cannot have a return value.
 * @topic Delegate
 */
DECLARE_MULTICAST_DELEGATE_RetVal(int, FBadMulticastRetVal);
/** @end */
/**
 * @begin dynamic-multicast-retval-CompileFail
 * @summary Dynamic multicast delegate cannot have a return value.
 * @topic Delegate
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_RetVal_OneParam(int, FBadDynMulticastRetVal, int, Value);
/** @end */
/**
 * @begin arity-ten-unsupported-CompileFail
 * @summary Arity above nine parameters is unsupported.
 * @topic Delegate
 */
DECLARE_DELEGATE_TenParams(FTooManyParams, int, int, int, int, int, int, int, int, int, int);
/** @end */
/**
 * @begin arity-mismatch-too-few-CompileFail
 * @summary OneParam macro with zero parameter types is rejected.
 * @topic Delegate
 */
DECLARE_DELEGATE_OneParam(FMissingParamType);
/** @end */
/**
 * @begin arity-mismatch-too-many-CompileFail
 * @summary OneParam macro with two parameter types is rejected.
 * @topic Delegate
 */
DECLARE_DELEGATE_OneParam(FExtraParamType, int, float);
/** @end */
