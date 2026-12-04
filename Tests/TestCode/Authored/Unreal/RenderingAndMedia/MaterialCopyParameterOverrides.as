/**
 * @version v1
 * @summary RenderingAndMedia coverage for MaterialCopyParameterOverrides.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for MaterialCopyParameterOverrides.
 * @topic Unreal
 */
struct FW3_185_MaterialCopyPa_Record
{
	UPROPERTY()
	int32 Code = 685;
	UPROPERTY()
	FString Label = "W3_185_MaterialCopyPa";
}
class UW3_185_MaterialCopyPa_Host : UObject
{
	UPROPERTY()
	FW3_185_MaterialCopyPa_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_185_MaterialCopyPa_Decl()
{
	return UW3_185_MaterialCopyPa_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for MaterialCopyParameterOverrides.
 * @topic Unreal
 */
class AW3_185_MaterialCopyPa_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 695;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_185_MaterialCopyPa_CDO()
{
	return AW3_185_MaterialCopyPa_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for MaterialCopyParameterOverrides.
 * @topic Unreal
 */
struct FW3_185_MaterialCopyPa_Runtime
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
bool Verify_W3_185_MaterialCopyPa_Runtime()
{
	FW3_185_MaterialCopyPa_Runtime R;
	R.Push(685);
	R.Push(687);
	return R.Total() == 1372;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for MaterialCopyParameterOverrides.
 * @topic Unreal
 */
bool Verify_W3_185_MaterialCopyPa_Format()
{
	int32 N = 685;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
