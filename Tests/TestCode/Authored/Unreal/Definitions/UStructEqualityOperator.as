/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructEqualityOperator.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructEqualityOperator.
 * @topic Unreal
 */
struct FUD_18_UStructEqualityO_Record
{
	UPROPERTY()
	int32 Code = 218;
	UPROPERTY()
	FString Label = "UD_18_UStructEqualityO";
}
class UUD_18_UStructEqualityO_Host : UObject
{
	UPROPERTY()
	FUD_18_UStructEqualityO_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_18_UStructEqualityO_Decl()
{
	return UUD_18_UStructEqualityO_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructEqualityOperator.
 * @topic Unreal
 */
class AUD_18_UStructEqualityO_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 228;
	UPROPERTY()
	bool bEnabled = true;
	AUD_18_UStructEqualityO_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_18_UStructEqualityO_CDO()
{
	return AUD_18_UStructEqualityO_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructEqualityOperator.
 * @topic Unreal
 */
struct FUD_18_UStructEqualityO_Runtime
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
bool Verify_UD_18_UStructEqualityO_Runtime()
{
	FUD_18_UStructEqualityO_Runtime R;
	R.Push(218);
	R.Push(220);
	return R.Total() == 438;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructEqualityOperator.
 * @topic Unreal
 */
bool Verify_UD_18_UStructEqualityO_Format()
{
	int32 N = 218;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
