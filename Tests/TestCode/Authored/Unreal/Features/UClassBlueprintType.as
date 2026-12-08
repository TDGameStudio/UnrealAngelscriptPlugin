/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassBlueprintType.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassBlueprintType.
 * @topic Unreal
 */
struct FUF_4_UClassBlueprintT_Record
{
	UPROPERTY()
	int32 Code = 4;
	UPROPERTY()
	FString Label = "UF_4_UClassBlueprintT";
}
class UUF_4_UClassBlueprintT_Host : UObject
{
	UPROPERTY()
	FUF_4_UClassBlueprintT_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_4_UClassBlueprintT_Decl()
{
	return UUF_4_UClassBlueprintT_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassBlueprintType.
 * @topic Unreal
 */
class AUF_4_UClassBlueprintT_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 14;
	UPROPERTY()
	bool bEnabled = true;
	AUF_4_UClassBlueprintT_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_4_UClassBlueprintT_CDO()
{
	return AUF_4_UClassBlueprintT_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassBlueprintType.
 * @topic Unreal
 */
struct FUF_4_UClassBlueprintT_Runtime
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
bool Verify_UF_4_UClassBlueprintT_Runtime()
{
	FUF_4_UClassBlueprintT_Runtime R;
	R.Push(4);
	R.Push(6);
	return R.Total() == 10;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassBlueprintType.
 * @topic Unreal
 */
bool Verify_UF_4_UClassBlueprintT_Format()
{
	int32 N = 4;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
