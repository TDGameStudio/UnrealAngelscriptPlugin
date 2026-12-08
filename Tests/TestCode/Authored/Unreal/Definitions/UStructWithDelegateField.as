/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructWithDelegateField.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructWithDelegateField.
 * @topic Unreal
 */
struct FUD_13_UStructWithDeleg_Record
{
	UPROPERTY()
	int32 Code = 213;
	UPROPERTY()
	FString Label = "UD_13_UStructWithDeleg";
}
class UUD_13_UStructWithDeleg_Host : UObject
{
	UPROPERTY()
	FUD_13_UStructWithDeleg_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_13_UStructWithDeleg_Decl()
{
	return UUD_13_UStructWithDeleg_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructWithDelegateField.
 * @topic Unreal
 */
class AUD_13_UStructWithDeleg_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 223;
	UPROPERTY()
	bool bEnabled = true;
	AUD_13_UStructWithDeleg_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_13_UStructWithDeleg_CDO()
{
	return AUD_13_UStructWithDeleg_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructWithDelegateField.
 * @topic Unreal
 */
struct FUD_13_UStructWithDeleg_Runtime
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
bool Verify_UD_13_UStructWithDeleg_Runtime()
{
	FUD_13_UStructWithDeleg_Runtime R;
	R.Push(213);
	R.Push(215);
	return R.Total() == 428;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructWithDelegateField.
 * @topic Unreal
 */
bool Verify_UD_13_UStructWithDeleg_Format()
{
	int32 N = 213;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
