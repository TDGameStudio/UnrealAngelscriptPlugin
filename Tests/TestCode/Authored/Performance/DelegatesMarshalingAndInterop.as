/**
 * @version v1
 * @summary Performance benchmarks: Delegate parameter marshaling (NoParam, MultiPrim, FString, FVector, UStruct+out) and Payload.
 * @topic Performance
 *
 * DelegatesMarshalingAndInterop // Delegate parameter marshaling and payload benchmarks.
 */
/**
 * @begin DelegatesMarshalingAndInterop
 * @summary Delegate parameter marshaling and payload benchmarks.
 * @topic Performance
 */
USTRUCT()
struct FPerfDelStruct
{
	UPROPERTY() int32 A = 0;
	UPROPERTY() FVector Pos;
	UPROPERTY() FString Tag;
}

DECLARE_DYNAMIC_DELEGATE(FPerfNoParamDel);
DECLARE_DYNAMIC_DELEGATE_FourParams(FPerfMultiPrimDel, int32, A, int32, B, float32, C, bool, D);
DECLARE_DYNAMIC_DELEGATE_OneParam(FPerfStringDel, FString, Text);
DECLARE_DYNAMIC_DELEGATE_OneParam(FPerfVectorDel, FVector, Pos);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FPerfStructOutDel, const FPerfDelStruct&, Data, int32&, OutSum);

UCLASS()
class UPerfMarshalReceiver : UObject
{
	int32 Acc = 0;

	UFUNCTION() void OnNoParam() { Acc += 1; }
	UFUNCTION() void OnMultiPrim(int32 A, int32 B, float32 C, bool D) { Acc += (A & 3) + (B & 3) + (D ? 1 : 0); }
	UFUNCTION() void OnString(FString Text) { Acc += Text.Len(); }
	UFUNCTION() void OnVector(FVector Pos) { Acc += int32(Pos.X); }
	UFUNCTION() void OnStructOut(const FPerfDelStruct& Data, int32& OutSum) { OutSum += Data.A + Data.Tag.Len(); }
	UFUNCTION() void OnPayload(int32 Value) { Acc += Value; }
}

int32 Perf_Delegate_Params_NoParam(int32 Loop)
{
	UPerfMarshalReceiver R = Cast<UPerfMarshalReceiver>(NewObject(GetTransientPackage(), UPerfMarshalReceiver::StaticClass()));
	FPerfNoParamDel D;
	D.BindUFunction(R, FName("OnNoParam"));
	for (int32 i = 0; i < Loop; ++i) D.Execute();
	return R.Acc;
}

int32 Perf_Delegate_Params_MultiPrim(int32 Loop)
{
	UPerfMarshalReceiver R = Cast<UPerfMarshalReceiver>(NewObject(GetTransientPackage(), UPerfMarshalReceiver::StaticClass()));
	FPerfMultiPrimDel D;
	D.BindUFunction(R, FName("OnMultiPrim"));
	for (int32 i = 0; i < Loop; ++i) D.Execute(i, i + 1, 1.5f, (i & 1) == 0);
	return R.Acc;
}

int32 Perf_Delegate_Params_String(int32 Loop)
{
	UPerfMarshalReceiver R = Cast<UPerfMarshalReceiver>(NewObject(GetTransientPackage(), UPerfMarshalReceiver::StaticClass()));
	FPerfStringDel D;
	D.BindUFunction(R, FName("OnString"));
	FString Sample = "PerfDelegatePayload";
	for (int32 i = 0; i < Loop; ++i) D.Execute(Sample);
	return R.Acc;
}

int32 Perf_Delegate_Params_Vector(int32 Loop)
{
	UPerfMarshalReceiver R = Cast<UPerfMarshalReceiver>(NewObject(GetTransientPackage(), UPerfMarshalReceiver::StaticClass()));
	FPerfVectorDel D;
	D.BindUFunction(R, FName("OnVector"));
	for (int32 i = 0; i < Loop; ++i) D.Execute(FVector(float64(i & 7), 2.0, 3.0));
	return R.Acc;
}

int32 Perf_Delegate_Params_StructAndOutRef(int32 Loop)
{
	UPerfMarshalReceiver R = Cast<UPerfMarshalReceiver>(NewObject(GetTransientPackage(), UPerfMarshalReceiver::StaticClass()));
	FPerfStructOutDel D;
	D.BindUFunction(R, FName("OnStructOut"));
	FPerfDelStruct Data;
	Data.A = 3;
	Data.Pos = FVector(1.0, 2.0, 3.0);
	Data.Tag = "Tag";
	int32 OutSum = 0;
	for (int32 i = 0; i < Loop; ++i) D.Execute(Data, OutSum);
	return OutSum;
}

int32 Perf_Delegate_WithPayload(int32 Loop)
{
	UPerfMarshalReceiver R = Cast<UPerfMarshalReceiver>(NewObject(GetTransientPackage(), UPerfMarshalReceiver::StaticClass()));
	FAngelscriptDelegateWithPayload Del;
	int32 Payload = 3;
	Del.BindWithPayload(R, FName("OnPayload"), Payload);
	for (int32 i = 0; i < Loop; ++i) Del.ExecuteIfBound();
	return R.Acc;
}
/** @end */
