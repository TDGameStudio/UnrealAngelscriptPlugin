/**
 * @version v1
 * @summary Gameplay coverage for ComponentCollisionProfile.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ComponentCollisionProfile.
 * @topic Unreal
 */
struct FW3_133_ComponentColli_Record
{
	UPROPERTY()
	int32 Code = 633;
	UPROPERTY()
	FString Label = "W3_133_ComponentColli";
}
class UW3_133_ComponentColli_Host : UObject
{
	UPROPERTY()
	FW3_133_ComponentColli_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_133_ComponentColli_Decl()
{
	return UW3_133_ComponentColli_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ComponentCollisionProfile.
 * @topic Unreal
 */
class AW3_133_ComponentColli_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 643;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_133_ComponentColli_CDO()
{
	return AW3_133_ComponentColli_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ComponentCollisionProfile.
 * @topic Unreal
 */
struct FW3_133_ComponentColli_Runtime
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
bool Verify_W3_133_ComponentColli_Runtime()
{
	FW3_133_ComponentColli_Runtime R;
	R.Push(633);
	R.Push(635);
	return R.Total() == 1268;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ComponentCollisionProfile.
 * @topic Unreal
 */
bool Verify_W3_133_ComponentColli_Format()
{
	int32 N = 633;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
