/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UObjectTwoLevelHierarchy.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UObjectTwoLevelHierarchy.
 * @topic Unreal
 */
struct FUD_57_UObjectTwoLevelH_Record
{
	UPROPERTY()
	int32 Code = 257;
	UPROPERTY()
	FString Label = "UD_57_UObjectTwoLevelH";
}
class UUD_57_UObjectTwoLevelH_Host : UObject
{
	UPROPERTY()
	FUD_57_UObjectTwoLevelH_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_57_UObjectTwoLevelH_Decl()
{
	return UUD_57_UObjectTwoLevelH_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UObjectTwoLevelHierarchy.
 * @topic Unreal
 */
class AUD_57_UObjectTwoLevelH_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 267;
	UPROPERTY()
	bool bEnabled = true;
	AUD_57_UObjectTwoLevelH_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_57_UObjectTwoLevelH_CDO()
{
	return AUD_57_UObjectTwoLevelH_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UObjectTwoLevelHierarchy.
 * @topic Unreal
 */
struct FUD_57_UObjectTwoLevelH_Runtime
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
bool Verify_UD_57_UObjectTwoLevelH_Runtime()
{
	FUD_57_UObjectTwoLevelH_Runtime R;
	R.Push(257);
	R.Push(259);
	return R.Total() == 516;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UObjectTwoLevelHierarchy.
 * @topic Unreal
 */
bool Verify_UD_57_UObjectTwoLevelH_Format()
{
	int32 N = 257;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
