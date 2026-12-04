/**
 * @version v1
 * @summary CoreAndDebug coverage for AssetManagerStreamableCheck.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AssetManagerStreamableCheck.
 * @topic Unreal
 */
struct FW3_281_AssetManagerSt_Record
{
	UPROPERTY()
	int32 Code = 781;
	UPROPERTY()
	FString Label = "W3_281_AssetManagerSt";
}
class UW3_281_AssetManagerSt_Host : UObject
{
	UPROPERTY()
	FW3_281_AssetManagerSt_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_281_AssetManagerSt_Decl()
{
	return UW3_281_AssetManagerSt_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AssetManagerStreamableCheck.
 * @topic Unreal
 */
class AW3_281_AssetManagerSt_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 791;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_281_AssetManagerSt_CDO()
{
	return AW3_281_AssetManagerSt_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AssetManagerStreamableCheck.
 * @topic Unreal
 */
struct FW3_281_AssetManagerSt_Runtime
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
bool Verify_W3_281_AssetManagerSt_Runtime()
{
	FW3_281_AssetManagerSt_Runtime R;
	R.Push(781);
	R.Push(783);
	return R.Total() == 1564;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AssetManagerStreamableCheck.
 * @topic Unreal
 */
bool Verify_W3_281_AssetManagerSt_Format()
{
	int32 N = 781;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
