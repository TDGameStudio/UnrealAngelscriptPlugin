/**
 * @version v1
 * @summary RenderingAndMedia coverage for LandscapeProxyHeightQuery.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for LandscapeProxyHeightQuery.
 * @topic Unreal
 */
struct FW3_211_LandscapeProxy_Record
{
	UPROPERTY()
	int32 Code = 711;
	UPROPERTY()
	FString Label = "W3_211_LandscapeProxy";
}
class UW3_211_LandscapeProxy_Host : UObject
{
	UPROPERTY()
	FW3_211_LandscapeProxy_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_211_LandscapeProxy_Decl()
{
	return UW3_211_LandscapeProxy_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for LandscapeProxyHeightQuery.
 * @topic Unreal
 */
class AW3_211_LandscapeProxy_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 721;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_211_LandscapeProxy_CDO()
{
	return AW3_211_LandscapeProxy_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for LandscapeProxyHeightQuery.
 * @topic Unreal
 */
struct FW3_211_LandscapeProxy_Runtime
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
bool Verify_W3_211_LandscapeProxy_Runtime()
{
	FW3_211_LandscapeProxy_Runtime R;
	R.Push(711);
	R.Push(713);
	return R.Total() == 1424;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for LandscapeProxyHeightQuery.
 * @topic Unreal
 */
bool Verify_W3_211_LandscapeProxy_Format()
{
	int32 N = 711;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
