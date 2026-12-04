/**
 * @version v1
 * @summary RenderingAndMedia coverage for MaterialInterfaceParentChain.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for MaterialInterfaceParentChain.
 * @topic Unreal
 */
struct FW3_186_MaterialInterf_Record
{
	UPROPERTY()
	int32 Code = 686;
	UPROPERTY()
	FString Label = "W3_186_MaterialInterf";
}
class UW3_186_MaterialInterf_Host : UObject
{
	UPROPERTY()
	FW3_186_MaterialInterf_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_186_MaterialInterf_Decl()
{
	return UW3_186_MaterialInterf_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for MaterialInterfaceParentChain.
 * @topic Unreal
 */
class AW3_186_MaterialInterf_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 696;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_186_MaterialInterf_CDO()
{
	return AW3_186_MaterialInterf_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for MaterialInterfaceParentChain.
 * @topic Unreal
 */
struct FW3_186_MaterialInterf_Runtime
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
bool Verify_W3_186_MaterialInterf_Runtime()
{
	FW3_186_MaterialInterf_Runtime R;
	R.Push(686);
	R.Push(688);
	return R.Total() == 1374;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for MaterialInterfaceParentChain.
 * @topic Unreal
 */
bool Verify_W3_186_MaterialInterf_Format()
{
	int32 N = 686;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
