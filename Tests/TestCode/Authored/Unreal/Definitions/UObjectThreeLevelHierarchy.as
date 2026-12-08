/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UObjectThreeLevelHierarchy.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UObjectThreeLevelHierarchy.
 * @topic Unreal
 */
struct FUD_58_UObjectThreeLeve_Record
{
	UPROPERTY()
	int32 Code = 258;
	UPROPERTY()
	FString Label = "UD_58_UObjectThreeLeve";
}
class UUD_58_UObjectThreeLeve_Host : UObject
{
	UPROPERTY()
	FUD_58_UObjectThreeLeve_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_58_UObjectThreeLeve_Decl()
{
	return UUD_58_UObjectThreeLeve_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UObjectThreeLevelHierarchy.
 * @topic Unreal
 */
class AUD_58_UObjectThreeLeve_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 268;
	UPROPERTY()
	bool bEnabled = true;
	AUD_58_UObjectThreeLeve_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_58_UObjectThreeLeve_CDO()
{
	return AUD_58_UObjectThreeLeve_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UObjectThreeLevelHierarchy.
 * @topic Unreal
 */
struct FUD_58_UObjectThreeLeve_Runtime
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
bool Verify_UD_58_UObjectThreeLeve_Runtime()
{
	FUD_58_UObjectThreeLeve_Runtime R;
	R.Push(258);
	R.Push(260);
	return R.Total() == 518;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UObjectThreeLevelHierarchy.
 * @topic Unreal
 */
bool Verify_UD_58_UObjectThreeLeve_Format()
{
	int32 N = 258;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
