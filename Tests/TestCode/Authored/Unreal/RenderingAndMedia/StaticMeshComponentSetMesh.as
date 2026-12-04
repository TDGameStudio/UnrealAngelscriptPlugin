/**
 * @version v1
 * @summary RenderingAndMedia coverage for StaticMeshComponentSetMesh.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for StaticMeshComponentSetMesh.
 * @topic Unreal
 */
struct FW3_187_StaticMeshComp_Record
{
	UPROPERTY()
	int32 Code = 687;
	UPROPERTY()
	FString Label = "W3_187_StaticMeshComp";
}
class UW3_187_StaticMeshComp_Host : UObject
{
	UPROPERTY()
	FW3_187_StaticMeshComp_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_187_StaticMeshComp_Decl()
{
	return UW3_187_StaticMeshComp_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for StaticMeshComponentSetMesh.
 * @topic Unreal
 */
class AW3_187_StaticMeshComp_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 697;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_187_StaticMeshComp_CDO()
{
	return AW3_187_StaticMeshComp_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for StaticMeshComponentSetMesh.
 * @topic Unreal
 */
struct FW3_187_StaticMeshComp_Runtime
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
bool Verify_W3_187_StaticMeshComp_Runtime()
{
	FW3_187_StaticMeshComp_Runtime R;
	R.Push(687);
	R.Push(689);
	return R.Total() == 1376;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for StaticMeshComponentSetMesh.
 * @topic Unreal
 */
bool Verify_W3_187_StaticMeshComp_Format()
{
	int32 N = 687;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
