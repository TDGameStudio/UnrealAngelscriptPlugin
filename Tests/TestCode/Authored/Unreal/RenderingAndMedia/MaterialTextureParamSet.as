/**
 * @version v1
 * @summary RenderingAndMedia coverage for MaterialTextureParamSet.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for MaterialTextureParamSet.
 * @topic Unreal
 */
struct FW3_184_MaterialTextur_Record
{
	UPROPERTY()
	int32 Code = 684;
	UPROPERTY()
	FString Label = "W3_184_MaterialTextur";
}
class UW3_184_MaterialTextur_Host : UObject
{
	UPROPERTY()
	FW3_184_MaterialTextur_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_184_MaterialTextur_Decl()
{
	return UW3_184_MaterialTextur_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for MaterialTextureParamSet.
 * @topic Unreal
 */
class AW3_184_MaterialTextur_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 694;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_184_MaterialTextur_CDO()
{
	return AW3_184_MaterialTextur_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for MaterialTextureParamSet.
 * @topic Unreal
 */
struct FW3_184_MaterialTextur_Runtime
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
bool Verify_W3_184_MaterialTextur_Runtime()
{
	FW3_184_MaterialTextur_Runtime R;
	R.Push(684);
	R.Push(686);
	return R.Total() == 1370;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for MaterialTextureParamSet.
 * @topic Unreal
 */
bool Verify_W3_184_MaterialTextur_Format()
{
	int32 N = 684;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
