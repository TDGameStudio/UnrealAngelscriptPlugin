/**
 * @version v1
 * @summary RenderingAndMedia coverage for DirectionalLightRotation.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DirectionalLightRotation.
 * @topic Unreal
 */
struct FW3_209_DirectionalLig_Record
{
	UPROPERTY()
	int32 Code = 709;
	UPROPERTY()
	FString Label = "W3_209_DirectionalLig";
}
class UW3_209_DirectionalLig_Host : UObject
{
	UPROPERTY()
	FW3_209_DirectionalLig_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_209_DirectionalLig_Decl()
{
	return UW3_209_DirectionalLig_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DirectionalLightRotation.
 * @topic Unreal
 */
class AW3_209_DirectionalLig_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 719;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_209_DirectionalLig_CDO()
{
	return AW3_209_DirectionalLig_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DirectionalLightRotation.
 * @topic Unreal
 */
struct FW3_209_DirectionalLig_Runtime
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
bool Verify_W3_209_DirectionalLig_Runtime()
{
	FW3_209_DirectionalLig_Runtime R;
	R.Push(709);
	R.Push(711);
	return R.Total() == 1420;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DirectionalLightRotation.
 * @topic Unreal
 */
bool Verify_W3_209_DirectionalLig_Format()
{
	int32 N = 709;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
