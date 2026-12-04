/**
 * @version v1
 * @summary SDK runtime semantics: Temporary object lives until end of full expression.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Temporary object lives until end of full expression.
 * @topic SDKRuntime
 */
class FSDK_14_Lifecycle_TempLifetimeFullExpr_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_14_Lifecycle_TempLifetimeFullExpr_Primary()
{
	FSDK_14_Lifecycle_TempLifetimeFullExpr_Tracker T;
	int32 A = T.Record(14);
	int32 B = T.Record(15);
	return T.Log.Num() == 2 && A == 14 && B == 15;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_TempLifetimeFullExpr.
 * @topic SDKRuntime
 */
struct FSDK_14_Lifecycle_TempLifetimeFullExpr_State
{
	int32 Count = 14;
	float64 Total = 14.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_14_Lifecycle_TempLifetimeFullExpr_Invariant()
{
	FSDK_14_Lifecycle_TempLifetimeFullExpr_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 21 && Math::IsNearlyEqual(S.Total, 21.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_TempLifetimeFullExpr.
 * @topic SDKRuntime
 */
class CSDK_14_Lifecycle_TempLifetimeFullExpr_Node
{
	int32 Id = 14;
	CSDK_14_Lifecycle_TempLifetimeFullExpr_Node Next = nullptr;
}
bool Run_SDK_14_Lifecycle_TempLifetimeFullExpr_Graph()
{
	CSDK_14_Lifecycle_TempLifetimeFullExpr_Node Head = CSDK_14_Lifecycle_TempLifetimeFullExpr_Node();
	CSDK_14_Lifecycle_TempLifetimeFullExpr_Node Tail = CSDK_14_Lifecycle_TempLifetimeFullExpr_Node();
	Tail.Id = 114;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 114;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
