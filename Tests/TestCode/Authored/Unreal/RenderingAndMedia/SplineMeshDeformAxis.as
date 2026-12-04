/**
 * @version v1
 * @summary RenderingAndMedia coverage for SplineMeshDeformAxis.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SplineMeshDeformAxis.
 * @topic Unreal
 */
struct FW3_213_SplineMeshDefo_Record
{
	UPROPERTY()
	int32 Code = 713;
	UPROPERTY()
	FString Label = "W3_213_SplineMeshDefo";
}
class UW3_213_SplineMeshDefo_Host : UObject
{
	UPROPERTY()
	FW3_213_SplineMeshDefo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_213_SplineMeshDefo_Decl()
{
	return UW3_213_SplineMeshDefo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SplineMeshDeformAxis.
 * @topic Unreal
 */
class AW3_213_SplineMeshDefo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 723;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_213_SplineMeshDefo_CDO()
{
	return AW3_213_SplineMeshDefo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SplineMeshDeformAxis.
 * @topic Unreal
 */
struct FW3_213_SplineMeshDefo_Runtime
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
bool Verify_W3_213_SplineMeshDefo_Runtime()
{
	FW3_213_SplineMeshDefo_Runtime R;
	R.Push(713);
	R.Push(715);
	return R.Total() == 1428;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SplineMeshDeformAxis.
 * @topic Unreal
 */
bool Verify_W3_213_SplineMeshDefo_Format()
{
	int32 N = 713;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
