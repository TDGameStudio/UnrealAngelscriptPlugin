/**
 * @version v1
 * @summary UE-AS frontend feature coverage for OverrideComponentMovementSubclass.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for OverrideComponentMovementSubclass.
 * @topic Unreal
 */
struct FUF_67_OverrideComponen_Record
{
	UPROPERTY()
	int32 Code = 67;
	UPROPERTY()
	FString Label = "UF_67_OverrideComponen";
}
class UUF_67_OverrideComponen_Host : UObject
{
	UPROPERTY()
	FUF_67_OverrideComponen_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_67_OverrideComponen_Decl()
{
	return UUF_67_OverrideComponen_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for OverrideComponentMovementSubclass.
 * @topic Unreal
 */
class AUF_67_OverrideComponen_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 77;
	UPROPERTY()
	bool bEnabled = true;
	AUF_67_OverrideComponen_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_67_OverrideComponen_CDO()
{
	return AUF_67_OverrideComponen_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for OverrideComponentMovementSubclass.
 * @topic Unreal
 */
struct FUF_67_OverrideComponen_Runtime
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
bool Verify_UF_67_OverrideComponen_Runtime()
{
	FUF_67_OverrideComponen_Runtime R;
	R.Push(67);
	R.Push(69);
	return R.Total() == 136;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for OverrideComponentMovementSubclass.
 * @topic Unreal
 */
bool Verify_UF_67_OverrideComponen_Format()
{
	int32 N = 67;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
