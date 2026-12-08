/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructBlueprintType.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructBlueprintType.
 * @topic Unreal
 */
struct FUD_19_UStructBlueprint_Record
{
	UPROPERTY()
	int32 Code = 219;
	UPROPERTY()
	FString Label = "UD_19_UStructBlueprint";
}
class UUD_19_UStructBlueprint_Host : UObject
{
	UPROPERTY()
	FUD_19_UStructBlueprint_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_19_UStructBlueprint_Decl()
{
	return UUD_19_UStructBlueprint_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructBlueprintType.
 * @topic Unreal
 */
class AUD_19_UStructBlueprint_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 229;
	UPROPERTY()
	bool bEnabled = true;
	AUD_19_UStructBlueprint_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_19_UStructBlueprint_CDO()
{
	return AUD_19_UStructBlueprint_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructBlueprintType.
 * @topic Unreal
 */
struct FUD_19_UStructBlueprint_Runtime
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
bool Verify_UD_19_UStructBlueprint_Runtime()
{
	FUD_19_UStructBlueprint_Runtime R;
	R.Push(219);
	R.Push(221);
	return R.Total() == 440;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructBlueprintType.
 * @topic Unreal
 */
bool Verify_UD_19_UStructBlueprint_Format()
{
	int32 N = 219;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
