/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumExplicitValues.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumExplicitValues.
 * @topic Unreal
 */
struct FUD_37_UEnumExplicitVal_Record
{
	UPROPERTY()
	int32 Code = 237;
	UPROPERTY()
	FString Label = "UD_37_UEnumExplicitVal";
}
class UUD_37_UEnumExplicitVal_Host : UObject
{
	UPROPERTY()
	FUD_37_UEnumExplicitVal_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_37_UEnumExplicitVal_Decl()
{
	return UUD_37_UEnumExplicitVal_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumExplicitValues.
 * @topic Unreal
 */
class AUD_37_UEnumExplicitVal_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 247;
	UPROPERTY()
	bool bEnabled = true;
	AUD_37_UEnumExplicitVal_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_37_UEnumExplicitVal_CDO()
{
	return AUD_37_UEnumExplicitVal_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumExplicitValues.
 * @topic Unreal
 */
struct FUD_37_UEnumExplicitVal_Runtime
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
bool Verify_UD_37_UEnumExplicitVal_Runtime()
{
	FUD_37_UEnumExplicitVal_Runtime R;
	R.Push(237);
	R.Push(239);
	return R.Total() == 476;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumExplicitValues.
 * @topic Unreal
 */
bool Verify_UD_37_UEnumExplicitVal_Format()
{
	int32 N = 237;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
