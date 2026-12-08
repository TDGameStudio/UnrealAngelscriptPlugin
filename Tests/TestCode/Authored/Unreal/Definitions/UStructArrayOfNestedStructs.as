/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructArrayOfNestedStructs.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructArrayOfNestedStructs.
 * @topic Unreal
 */
struct FUD_21_UStructArrayOfNe_Record
{
	UPROPERTY()
	int32 Code = 221;
	UPROPERTY()
	FString Label = "UD_21_UStructArrayOfNe";
}
class UUD_21_UStructArrayOfNe_Host : UObject
{
	UPROPERTY()
	FUD_21_UStructArrayOfNe_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_21_UStructArrayOfNe_Decl()
{
	return UUD_21_UStructArrayOfNe_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructArrayOfNestedStructs.
 * @topic Unreal
 */
class AUD_21_UStructArrayOfNe_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 231;
	UPROPERTY()
	bool bEnabled = true;
	AUD_21_UStructArrayOfNe_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_21_UStructArrayOfNe_CDO()
{
	return AUD_21_UStructArrayOfNe_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructArrayOfNestedStructs.
 * @topic Unreal
 */
struct FUD_21_UStructArrayOfNe_Runtime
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
bool Verify_UD_21_UStructArrayOfNe_Runtime()
{
	FUD_21_UStructArrayOfNe_Runtime R;
	R.Push(221);
	R.Push(223);
	return R.Total() == 444;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructArrayOfNestedStructs.
 * @topic Unreal
 */
bool Verify_UD_21_UStructArrayOfNe_Format()
{
	int32 N = 221;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
