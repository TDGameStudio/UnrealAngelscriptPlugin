/**
 * @summary Compile-fail diagnostics for delegate payload errors and anonymous function rejection.
 * @topic Language, Delegate, CoreTest, CompileFail
 */

/**
 * @begin escaping-ref-payload-CompileFail
 * @summary Binding a reference payload that could escape the stack is rejected.
 */
DECLARE_DELEGATE_OneParam(FRefPayloadDel, int);
void TakeRefPayload(int X, int& Ref) { Ref += X; }
void Test() { int Local = 1; FRefPayloadDel D; D.Bind(TakeRefPayload, Local); }
/** @end */

/**
 * @begin payload-type-mismatch-CompileFail
 * @summary Binding a payload with incompatible type is rejected.
 */
DECLARE_DELEGATE_OneParam(FTypePayloadDel, int);
void TakeIntPayload(int X, int Bonus) {}
void Test() { FTypePayloadDel D; D.Bind(TakeIntPayload, true); }
/** @end */

/**
 * @begin payload-count-mismatch-CompileFail
 * @summary Supplying more payload arguments than trailing parameters is rejected.
 */
DECLARE_DELEGATE_OneParam(FCountPayloadDel, int);
void TakeOneExtra(int X, int Bonus) {}
void Test() { FCountPayloadDel D; D.Bind(TakeOneExtra, 1, 2); }
/** @end */

/**
 * @begin lambda-bind-CompileFail
 * @summary Anonymous function expressions remain rejected in delegate Bind.
 */
DECLARE_DELEGATE_OneParam(FLambdaDel, int);
void Test() { FLambdaDel D; D.Bind(function(int X) {}); }
/** @end */
