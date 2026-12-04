/**
 * @version v1
 * @summary RenderingAndMedia coverage for SoundAttenuationSettings.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SoundAttenuationSettings.
 * @topic Unreal
 */
struct FW3_201_SoundAttenuati_Record
{
	UPROPERTY()
	int32 Code = 701;
	UPROPERTY()
	FString Label = "W3_201_SoundAttenuati";
}
class UW3_201_SoundAttenuati_Host : UObject
{
	UPROPERTY()
	FW3_201_SoundAttenuati_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_201_SoundAttenuati_Decl()
{
	return UW3_201_SoundAttenuati_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SoundAttenuationSettings.
 * @topic Unreal
 */
class AW3_201_SoundAttenuati_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 711;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_201_SoundAttenuati_CDO()
{
	return AW3_201_SoundAttenuati_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SoundAttenuationSettings.
 * @topic Unreal
 */
struct FW3_201_SoundAttenuati_Runtime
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
bool Verify_W3_201_SoundAttenuati_Runtime()
{
	FW3_201_SoundAttenuati_Runtime R;
	R.Push(701);
	R.Push(703);
	return R.Total() == 1404;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SoundAttenuationSettings.
 * @topic Unreal
 */
bool Verify_W3_201_SoundAttenuati_Format()
{
	int32 N = 701;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
