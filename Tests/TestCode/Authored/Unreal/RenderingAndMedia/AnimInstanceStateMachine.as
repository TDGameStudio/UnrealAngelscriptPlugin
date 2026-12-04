/**
 * @version v1
 * @summary RenderingAndMedia coverage for AnimInstanceStateMachine.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AnimInstanceStateMachine.
 * @topic Unreal
 */
struct FW3_194_AnimInstanceSt_Record
{
	UPROPERTY()
	int32 Code = 694;
	UPROPERTY()
	FString Label = "W3_194_AnimInstanceSt";
}
class UW3_194_AnimInstanceSt_Host : UObject
{
	UPROPERTY()
	FW3_194_AnimInstanceSt_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_194_AnimInstanceSt_Decl()
{
	return UW3_194_AnimInstanceSt_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AnimInstanceStateMachine.
 * @topic Unreal
 */
class AW3_194_AnimInstanceSt_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 704;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_194_AnimInstanceSt_CDO()
{
	return AW3_194_AnimInstanceSt_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AnimInstanceStateMachine.
 * @topic Unreal
 */
struct FW3_194_AnimInstanceSt_Runtime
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
bool Verify_W3_194_AnimInstanceSt_Runtime()
{
	FW3_194_AnimInstanceSt_Runtime R;
	R.Push(694);
	R.Push(696);
	return R.Total() == 1390;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AnimInstanceStateMachine.
 * @topic Unreal
 */
bool Verify_W3_194_AnimInstanceSt_Format()
{
	int32 N = 694;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
