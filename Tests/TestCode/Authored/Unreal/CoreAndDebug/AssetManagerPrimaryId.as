/**
 * @version v1
 * @summary CoreAndDebug coverage for AssetManagerPrimaryId.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AssetManagerPrimaryId.
 * @topic Unreal
 */
struct FW3_280_AssetManagerPr_Record
{
	UPROPERTY()
	int32 Code = 780;
	UPROPERTY()
	FString Label = "W3_280_AssetManagerPr";
}
class UW3_280_AssetManagerPr_Host : UObject
{
	UPROPERTY()
	FW3_280_AssetManagerPr_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_280_AssetManagerPr_Decl()
{
	return UW3_280_AssetManagerPr_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AssetManagerPrimaryId.
 * @topic Unreal
 */
class AW3_280_AssetManagerPr_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 790;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_280_AssetManagerPr_CDO()
{
	return AW3_280_AssetManagerPr_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AssetManagerPrimaryId.
 * @topic Unreal
 */
struct FW3_280_AssetManagerPr_Runtime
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
bool Verify_W3_280_AssetManagerPr_Runtime()
{
	FW3_280_AssetManagerPr_Runtime R;
	R.Push(780);
	R.Push(782);
	return R.Total() == 1562;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AssetManagerPrimaryId.
 * @topic Unreal
 */
bool Verify_W3_280_AssetManagerPr_Format()
{
	int32 N = 780;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
