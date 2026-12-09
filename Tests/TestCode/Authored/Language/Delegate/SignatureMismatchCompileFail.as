/**
 * @version v1
 * @summary Compile-fail diagnostics for delegate signature, arity, receiver, and assignment mismatches.
 * @topic Language
 * @topic Delegate
 *
 * return-type-mismatch-CompileFail           // Binding void function to int-returning delegate fails.
 * arity-too-many-CompileFail                 // Binding two-param function to one-param delegate without payload fails.
 * arity-too-few-CompileFail                  // Binding zero-param function to one-param delegate fails.
 * param-type-mismatch-CompileFail            // Binding bool parameter to int delegate fails.
 * incompatible-delegate-assign-CompileFail   // Assigning distinct delegate types fails.
 * wrong-receiver-type-CompileFail            // Binding member of class B on receiver instance of class A fails.
 */
/**
 * @begin return-type-mismatch-CompileFail
 * @summary Binding void function to int-returning delegate fails.
 * @topic Delegate
 */
DECLARE_DELEGATE_RetVal_OneParam(int, FRetInt, int);
void WrongReturn(int X) {}
void Test() { FRetInt D; D.Bind(WrongReturn); }
/** @end */
/**
 * @begin arity-too-many-CompileFail
 * @summary Binding two-param function to one-param delegate without payload fails.
 * @topic Delegate
 */
DECLARE_DELEGATE_OneParam(FOneInt, int);
void TwoInts(int A, int B) {}
void Test() { FOneInt D; D.Bind(TwoInts); }
/** @end */
/**
 * @begin arity-too-few-CompileFail
 * @summary Binding zero-param function to one-param delegate fails.
 * @topic Delegate
 */
DECLARE_DELEGATE_OneParam(FNeedOne, int);
void ZeroArgs() {}
void Test() { FNeedOne D; D.Bind(ZeroArgs); }
/** @end */
/**
 * @begin param-type-mismatch-CompileFail
 * @summary Binding bool parameter to int delegate fails.
 * @topic Delegate
 */
DECLARE_DELEGATE_OneParam(FExpectInt, int);
void TakeBool(bool B) {}
void Test() { FExpectInt D; D.Bind(TakeBool); }
/** @end */
/**
 * @begin incompatible-delegate-assign-CompileFail
 * @summary Assigning distinct delegate types fails.
 * @topic Delegate
 */
DECLARE_DELEGATE_OneParam(FDelA, int);
DECLARE_DELEGATE_OneParam(FDelB, int);
void Test() { FDelA A; FDelB B; A = B; }
/** @end */
/**
 * @begin wrong-receiver-type-CompileFail
 * @summary Binding member of class B on receiver instance of class A fails.
 * @topic Delegate
 */
DECLARE_DELEGATE(FAct);
class FA { void Foo() {} }
class FB { void Bar() {} }
void Test() { FA A; FAct D; D.Bind(A, FB::Bar); }
/** @end */
