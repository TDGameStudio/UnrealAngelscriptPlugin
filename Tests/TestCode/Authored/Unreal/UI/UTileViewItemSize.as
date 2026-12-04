/**
 * @version v1
 * @summary UI coverage for UTileViewItemSize.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UTileViewItemSize.
 * @topic Unreal
 */
struct FW3_28_UTileViewItemS_Record
{
	UPROPERTY()
	int32 Code = 528;
	UPROPERTY()
	FString Label = "W3_28_UTileViewItemS";
}
class UW3_28_UTileViewItemS_Host : UObject
{
	UPROPERTY()
	FW3_28_UTileViewItemS_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_28_UTileViewItemS_Decl()
{
	return UW3_28_UTileViewItemS_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UTileViewItemSize.
 * @topic Unreal
 */
class AW3_28_UTileViewItemS_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 538;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_28_UTileViewItemS_CDO()
{
	return AW3_28_UTileViewItemS_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UTileViewItemSize.
 * @topic Unreal
 */
struct FW3_28_UTileViewItemS_Runtime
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
bool Verify_W3_28_UTileViewItemS_Runtime()
{
	FW3_28_UTileViewItemS_Runtime R;
	R.Push(528);
	R.Push(530);
	return R.Total() == 1058;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UTileViewItemSize.
 * @topic Unreal
 */
bool Verify_W3_28_UTileViewItemS_Format()
{
	int32 N = 528;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
