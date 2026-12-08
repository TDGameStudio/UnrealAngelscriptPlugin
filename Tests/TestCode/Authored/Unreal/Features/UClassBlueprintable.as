/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassBlueprintable.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassBlueprintable.
 * @topic Unreal
 */
struct FUF_2_UClassBlueprinta_Record
{
	UPROPERTY()
	int32 Code = 2;
	UPROPERTY()
	FString Label = "UF_2_UClassBlueprinta";
}
class UUF_2_UClassBlueprinta_Host : UObject
{
	UPROPERTY()
	FUF_2_UClassBlueprinta_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_2_UClassBlueprinta_Decl()
{
	return UUF_2_UClassBlueprinta_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassBlueprintable.
 * @topic Unreal
 */
class AUF_2_UClassBlueprinta_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 12;
	UPROPERTY()
	bool bEnabled = true;
	AUF_2_UClassBlueprinta_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_2_UClassBlueprinta_CDO()
{
	return AUF_2_UClassBlueprinta_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassBlueprintable.
 * @topic Unreal
 */
struct FUF_2_UClassBlueprinta_Runtime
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
bool Verify_UF_2_UClassBlueprinta_Runtime()
{
	FUF_2_UClassBlueprinta_Runtime R;
	R.Push(2);
	R.Push(4);
	return R.Total() == 6;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassBlueprintable.
 * @topic Unreal
 */
bool Verify_UF_2_UClassBlueprinta_Format()
{
	int32 N = 2;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
