/**
 * @version v1
 * @summary SDK runtime semantics: Struct return preserves exact field state.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Struct return preserves exact field state.
 * @topic SDKRuntime
 */
class FSDK_16_Lifecycle_ReturnValueOptimization_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_16_Lifecycle_ReturnValueOptimization_Primary()
{
	FSDK_16_Lifecycle_ReturnValueOptimization_Tracker T;
	int32 A = T.Record(16);
	int32 B = T.Record(17);
	return T.Log.Num() == 2 && A == 16 && B == 17;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_ReturnValueOptimization.
 * @topic SDKRuntime
 */
struct FSDK_16_Lifecycle_ReturnValueOptimization_State
{
	int32 Count = 16;
	float64 Total = 16.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_16_Lifecycle_ReturnValueOptimization_Invariant()
{
	FSDK_16_Lifecycle_ReturnValueOptimization_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 23 && Math::IsNearlyEqual(S.Total, 23.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_ReturnValueOptimization.
 * @topic SDKRuntime
 */
class CSDK_16_Lifecycle_ReturnValueOptimization_Node
{
	int32 Id = 16;
	CSDK_16_Lifecycle_ReturnValueOptimization_Node Next = nullptr;
}
bool Run_SDK_16_Lifecycle_ReturnValueOptimization_Graph()
{
	CSDK_16_Lifecycle_ReturnValueOptimization_Node Head = CSDK_16_Lifecycle_ReturnValueOptimization_Node();
	CSDK_16_Lifecycle_ReturnValueOptimization_Node Tail = CSDK_16_Lifecycle_ReturnValueOptimization_Node();
	Tail.Id = 116;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 116;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
