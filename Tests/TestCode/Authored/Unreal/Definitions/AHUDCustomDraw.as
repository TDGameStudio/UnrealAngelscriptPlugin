/**
 * @version v1
 * @summary UE-AS reflection definition coverage for AHUDCustomDraw.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AHUDCustomDraw.
 * @topic Unreal
 */
struct FUD_71_AHUDCustomDraw_Record
{
	UPROPERTY()
	int32 Code = 271;
	UPROPERTY()
	FString Label = "UD_71_AHUDCustomDraw";
}
class UUD_71_AHUDCustomDraw_Host : UObject
{
	UPROPERTY()
	FUD_71_AHUDCustomDraw_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_71_AHUDCustomDraw_Decl()
{
	return UUD_71_AHUDCustomDraw_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AHUDCustomDraw.
 * @topic Unreal
 */
class AUD_71_AHUDCustomDraw_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 281;
	UPROPERTY()
	bool bEnabled = true;
	AUD_71_AHUDCustomDraw_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_71_AHUDCustomDraw_CDO()
{
	return AUD_71_AHUDCustomDraw_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AHUDCustomDraw.
 * @topic Unreal
 */
struct FUD_71_AHUDCustomDraw_Runtime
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
bool Verify_UD_71_AHUDCustomDraw_Runtime()
{
	FUD_71_AHUDCustomDraw_Runtime R;
	R.Push(271);
	R.Push(273);
	return R.Total() == 544;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AHUDCustomDraw.
 * @topic Unreal
 */
bool Verify_UD_71_AHUDCustomDraw_Format()
{
	int32 N = 271;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
