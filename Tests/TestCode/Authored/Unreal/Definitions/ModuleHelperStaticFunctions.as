/**
 * @version v1
 * @summary UE-AS reflection definition coverage for ModuleHelperStaticFunctions.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ModuleHelperStaticFunctions.
 * @topic Unreal
 */
struct FUD_109_ModuleHelperStat_Record
{
	UPROPERTY()
	int32 Code = 309;
	UPROPERTY()
	FString Label = "UD_109_ModuleHelperStat";
}
class UUD_109_ModuleHelperStat_Host : UObject
{
	UPROPERTY()
	FUD_109_ModuleHelperStat_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_109_ModuleHelperStat_Decl()
{
	return UUD_109_ModuleHelperStat_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ModuleHelperStaticFunctions.
 * @topic Unreal
 */
class AUD_109_ModuleHelperStat_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 319;
	UPROPERTY()
	bool bEnabled = true;
	AUD_109_ModuleHelperStat_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_109_ModuleHelperStat_CDO()
{
	return AUD_109_ModuleHelperStat_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ModuleHelperStaticFunctions.
 * @topic Unreal
 */
struct FUD_109_ModuleHelperStat_Runtime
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
bool Verify_UD_109_ModuleHelperStat_Runtime()
{
	FUD_109_ModuleHelperStat_Runtime R;
	R.Push(309);
	R.Push(311);
	return R.Total() == 620;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ModuleHelperStaticFunctions.
 * @topic Unreal
 */
bool Verify_UD_109_ModuleHelperStat_Format()
{
	int32 N = 309;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
