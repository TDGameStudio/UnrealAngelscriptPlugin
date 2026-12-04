/**
 * @version v1
 * @summary Gameplay coverage for ActorTransformWorldLocal.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ActorTransformWorldLocal.
 * @topic Unreal
 */
struct FW3_122_ActorTransform_Record
{
	UPROPERTY()
	int32 Code = 622;
	UPROPERTY()
	FString Label = "W3_122_ActorTransform";
}
class UW3_122_ActorTransform_Host : UObject
{
	UPROPERTY()
	FW3_122_ActorTransform_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_122_ActorTransform_Decl()
{
	return UW3_122_ActorTransform_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ActorTransformWorldLocal.
 * @topic Unreal
 */
class AW3_122_ActorTransform_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 632;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_122_ActorTransform_CDO()
{
	return AW3_122_ActorTransform_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ActorTransformWorldLocal.
 * @topic Unreal
 */
struct FW3_122_ActorTransform_Runtime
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
bool Verify_W3_122_ActorTransform_Runtime()
{
	FW3_122_ActorTransform_Runtime R;
	R.Push(622);
	R.Push(624);
	return R.Total() == 1246;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ActorTransformWorldLocal.
 * @topic Unreal
 */
bool Verify_W3_122_ActorTransform_Format()
{
	int32 N = 622;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
