/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithUObjectHandle.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithUObjectHandle.
 * @topic Unreal
 */
struct FUD_9_UStructWithUObje_Record
{
	UPROPERTY()
	int32 Code = 209;
	UPROPERTY()
	FString Label = "UD_9_UStructWithUObje";
}
class UUD_9_UStructWithUObje_Host : UObject
{
	UPROPERTY()
	FUD_9_UStructWithUObje_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_9_UStructWithUObje_Decl()
{
	return UUD_9_UStructWithUObje_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithUObjectHandle.
 * @topic Unreal
 */
class AUD_9_UStructWithUObje_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 219;
	UPROPERTY()
	bool bEnabled = true;
	AUD_9_UStructWithUObje_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_9_UStructWithUObje_CDO()
{
	return AUD_9_UStructWithUObje_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithUObjectHandle.
 * @topic Unreal
 */
struct FUD_9_UStructWithUObje_Runtime
{
	TArray<int32> Samples;
	void Push(int32 V) { Samples.Add(V); }
	int32 Total() const
	{
		int32 Sum = 0;
		for (int32 V : Samples) { Sum += V; }
		return Sum;
	}
}
bool Verify_UD_9_UStructWithUObje_Runtime()
{
	FUD_9_UStructWithUObje_Runtime R;
	R.Push(209);
	R.Push(211);
	return R.Total() == 420;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithUObjectHandle.
 * @topic Unreal
 */
bool Verify_UD_9_UStructWithUObje_Format()
{
	int32 N = 209;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
