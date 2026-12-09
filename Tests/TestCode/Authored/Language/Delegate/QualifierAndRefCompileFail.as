/**
 * @version v1
 * @summary Compile-fail diagnostics for receiver constness and incompatible member/signature bindings.
 * @topic Language
 * @topic Delegate
 *
 * nonconst-method-on-const-receiver-CompileFail  // Binding a non-const member function on a const receiver is rejected.
 * wrong-return-multicast-CompileFail             // Adding a non-void function to a multicast delegate is rejected.
 */
/**
 * @begin nonconst-method-on-const-receiver-CompileFail
 * @summary Binding a non-const member function on a const receiver is rejected.
 * @topic Delegate
 */
DECLARE_DELEGATE(FRecvDel);
class FMutableObj { int X = 0; void Mutate() { X += 1; } }
void TryBindConst(const FMutableObj& Obj) { FRecvDel D; D.Bind(Obj, FMutableObj::Mutate); }
/** @end */
/**
 * @begin wrong-return-multicast-CompileFail
 * @summary Adding an int-returning function to a void multicast delegate is rejected.
 * @topic Delegate
 */
DECLARE_MULTICAST_DELEGATE_OneParam(FVoidMulti, int);
int ReturnInt(int V) { return V; }
void Test() { FVoidMulti M; M.Add(ReturnInt); }
/** @end */
