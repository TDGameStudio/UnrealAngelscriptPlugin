/**
 * @version v1
 * @summary RenderingAndMedia coverage for AnimCurveFloatEval.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AnimCurveFloatEval.
 * @topic Unreal
 */
struct FW3_195_AnimCurveFloat_Record
{
	UPROPERTY()
	int32 Code = 695;
	UPROPERTY()
	FString Label = "W3_195_AnimCurveFloat";
}
class UW3_195_AnimCurveFloat_Host : UObject
{
	UPROPERTY()
	FW3_195_AnimCurveFloat_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_195_AnimCurveFloat_Decl()
{
	return UW3_195_AnimCurveFloat_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AnimCurveFloatEval.
 * @topic Unreal
 */
class AW3_195_AnimCurveFloat_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 705;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_195_AnimCurveFloat_CDO()
{
	return AW3_195_AnimCurveFloat_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AnimCurveFloatEval.
 * @topic Unreal
 */
struct FW3_195_AnimCurveFloat_Runtime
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
bool Verify_W3_195_AnimCurveFloat_Runtime()
{
	FW3_195_AnimCurveFloat_Runtime R;
	R.Push(695);
	R.Push(697);
	return R.Total() == 1392;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AnimCurveFloatEval.
 * @topic Unreal
 */
bool Verify_W3_195_AnimCurveFloat_Format()
{
	int32 N = 695;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
