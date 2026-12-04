/**
 * @version v1
 * @summary RenderingAndMedia coverage for SkeletalMeshMorphTarget.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SkeletalMeshMorphTarget.
 * @topic Unreal
 */
struct FW3_190_SkeletalMeshMo_Record
{
	UPROPERTY()
	int32 Code = 690;
	UPROPERTY()
	FString Label = "W3_190_SkeletalMeshMo";
}
class UW3_190_SkeletalMeshMo_Host : UObject
{
	UPROPERTY()
	FW3_190_SkeletalMeshMo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_190_SkeletalMeshMo_Decl()
{
	return UW3_190_SkeletalMeshMo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SkeletalMeshMorphTarget.
 * @topic Unreal
 */
class AW3_190_SkeletalMeshMo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 700;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_190_SkeletalMeshMo_CDO()
{
	return AW3_190_SkeletalMeshMo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SkeletalMeshMorphTarget.
 * @topic Unreal
 */
struct FW3_190_SkeletalMeshMo_Runtime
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
bool Verify_W3_190_SkeletalMeshMo_Runtime()
{
	FW3_190_SkeletalMeshMo_Runtime R;
	R.Push(690);
	R.Push(692);
	return R.Total() == 1382;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SkeletalMeshMorphTarget.
 * @topic Unreal
 */
bool Verify_W3_190_SkeletalMeshMo_Format()
{
	int32 N = 690;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
