/**
 * @summary Compile-fail cases for leftover event introducers.
 * @topic Language, Event, CoreTest, CompileFail
 */

/**
 * @begin leftover-event-keyword
 * @summary The removed event keyword is not a callable introducer.
 * @topic Negative
 */
event void FOnChanged();
/** @end */

/**
 * @begin leftover-event-keyword-with-parameter
 * @summary A leftover event introducer with a parameter is still rejected.
 * @topic Negative
 */
event void FOnValue(int Value);
/** @end */
