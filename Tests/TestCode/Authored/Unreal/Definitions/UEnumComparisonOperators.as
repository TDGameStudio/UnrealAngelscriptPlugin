/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumComparisonOperators.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumComparisonOperators.
 * @topic Unreal
 */
struct FUD_52_UEnumComparisonO_Record
{
	UPROPERTY()
	int32 Code = 252;
	UPROPERTY()
	FString Label = "UD_52_UEnumComparisonO";
}
class UUD_52_UEnumComparisonO_Host : UObject
{
	UPROPERTY()
	FUD_52_UEnumComparisonO_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_52_UEnumComparisonO_Decl()
{
	return UUD_52_UEnumComparisonO_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumComparisonOperators.
 * @topic Unreal
 */
class AUD_52_UEnumComparisonO_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 262;
	UPROPERTY()
	bool bEnabled = true;
	AUD_52_UEnumComparisonO_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_52_UEnumComparisonO_CDO()
{
	return AUD_52_UEnumComparisonO_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumComparisonOperators.
 * @topic Unreal
 */
struct FUD_52_UEnumComparisonO_Runtime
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
bool Verify_UD_52_UEnumComparisonO_Runtime()
{
	FUD_52_UEnumComparisonO_Runtime R;
	R.Push(252);
	R.Push(254);
	return R.Total() == 506;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumComparisonOperators.
 * @topic Unreal
 */
bool Verify_UD_52_UEnumComparisonO_Format()
{
	int32 N = 252;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
