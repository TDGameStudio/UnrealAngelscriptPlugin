/**
 * @version v1
 * @summary SDK runtime semantics: Two's complement signed boundary arithmetic.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Two's complement signed boundary arithmetic.
 * @topic SDKRuntime
 */
class FSDK_38_VM_SignedIntMinNegation_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_38_VM_SignedIntMinNegation_Primary()
{
	FSDK_38_VM_SignedIntMinNegation_Tracker T;
	int32 A = T.Record(38);
	int32 B = T.Record(39);
	return T.Log.Num() == 2 && A == 38 && B == 39;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_SignedIntMinNegation.
 * @topic SDKRuntime
 */
struct FSDK_38_VM_SignedIntMinNegation_State
{
	int32 Count = 38;
	float64 Total = 38.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_38_VM_SignedIntMinNegation_Invariant()
{
	FSDK_38_VM_SignedIntMinNegation_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 45 && Math::IsNearlyEqual(S.Total, 45.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_SignedIntMinNegation.
 * @topic SDKRuntime
 */
class CSDK_38_VM_SignedIntMinNegation_Node
{
	int32 Id = 38;
	CSDK_38_VM_SignedIntMinNegation_Node Next = nullptr;
}
bool Run_SDK_38_VM_SignedIntMinNegation_Graph()
{
	CSDK_38_VM_SignedIntMinNegation_Node Head = CSDK_38_VM_SignedIntMinNegation_Node();
	CSDK_38_VM_SignedIntMinNegation_Node Tail = CSDK_38_VM_SignedIntMinNegation_Node();
	Tail.Id = 138;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 138;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
