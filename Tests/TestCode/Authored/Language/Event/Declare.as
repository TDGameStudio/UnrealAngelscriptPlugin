/**
 * @summary DECLARE-based multicast event callable-type declarations.
 * @topic Language, Event, CoreHost, Positive, JIT
 */

/**
 * @begin declare-event
 * @summary An ordinary multicast delegate with an empty parameter list.
 */
DECLARE_MULTICAST_DELEGATE(FDeclareEvent);
/** @end */

/**
 * @begin declare-event-with-parameter
 * @summary An ordinary multicast OneParam delegate.
 */
DECLARE_MULTICAST_DELEGATE_OneParam(FDeclareEventWithParameter, int);
/** @end */
