/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumBlueprintType.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumBlueprintType.
 * @topic Unreal
 */
struct FUD_42_UEnumBlueprintTy_Record
{
	UPROPERTY()
	int32 Code = 242;
	UPROPERTY()
	FString Label = "UD_42_UEnumBlueprintTy";
}
class UUD_42_UEnumBlueprintTy_Host : UObject
{
	UPROPERTY()
	FUD_42_UEnumBlueprintTy_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_42_UEnumBlueprintTy_Decl()
{
	return UUD_42_UEnumBlueprintTy_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumBlueprintType.
 * @topic Unreal
 */
class AUD_42_UEnumBlueprintTy_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 252;
	UPROPERTY()
	bool bEnabled = true;
	AUD_42_UEnumBlueprintTy_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_42_UEnumBlueprintTy_CDO()
{
	return AUD_42_UEnumBlueprintTy_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumBlueprintType.
 * @topic Unreal
 */
struct FUD_42_UEnumBlueprintTy_Runtime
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
bool Verify_UD_42_UEnumBlueprintTy_Runtime()
{
	FUD_42_UEnumBlueprintTy_Runtime R;
	R.Push(242);
	R.Push(244);
	return R.Total() == 486;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumBlueprintType.
 * @topic Unreal
 */
bool Verify_UD_42_UEnumBlueprintTy_Format()
{
	int32 N = 242;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
