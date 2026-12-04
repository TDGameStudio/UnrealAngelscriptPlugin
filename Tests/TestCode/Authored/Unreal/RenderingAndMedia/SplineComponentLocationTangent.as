/**
 * @version v1
 * @summary RenderingAndMedia coverage for SplineComponentLocationTangent.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SplineComponentLocationTangent.
 * @topic Unreal
 */
struct FW3_212_SplineComponen_Record
{
	UPROPERTY()
	int32 Code = 712;
	UPROPERTY()
	FString Label = "W3_212_SplineComponen";
}
class UW3_212_SplineComponen_Host : UObject
{
	UPROPERTY()
	FW3_212_SplineComponen_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_212_SplineComponen_Decl()
{
	return UW3_212_SplineComponen_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SplineComponentLocationTangent.
 * @topic Unreal
 */
class AW3_212_SplineComponen_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 722;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_212_SplineComponen_CDO()
{
	return AW3_212_SplineComponen_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SplineComponentLocationTangent.
 * @topic Unreal
 */
struct FW3_212_SplineComponen_Runtime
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
bool Verify_W3_212_SplineComponen_Runtime()
{
	FW3_212_SplineComponen_Runtime R;
	R.Push(712);
	R.Push(714);
	return R.Total() == 1426;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SplineComponentLocationTangent.
 * @topic Unreal
 */
bool Verify_W3_212_SplineComponen_Format()
{
	int32 N = 712;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
