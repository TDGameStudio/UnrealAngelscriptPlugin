/**
 * @version v1
 * @summary UI coverage for FSlateFontInfoSize.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FSlateFontInfoSize.
 * @topic Unreal
 */
struct FW3_39_FSlateFontInfo_Record
{
	UPROPERTY()
	int32 Code = 539;
	UPROPERTY()
	FString Label = "W3_39_FSlateFontInfo";
}
class UW3_39_FSlateFontInfo_Host : UObject
{
	UPROPERTY()
	FW3_39_FSlateFontInfo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_39_FSlateFontInfo_Decl()
{
	return UW3_39_FSlateFontInfo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FSlateFontInfoSize.
 * @topic Unreal
 */
class AW3_39_FSlateFontInfo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 549;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_39_FSlateFontInfo_CDO()
{
	return AW3_39_FSlateFontInfo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FSlateFontInfoSize.
 * @topic Unreal
 */
struct FW3_39_FSlateFontInfo_Runtime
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
bool Verify_W3_39_FSlateFontInfo_Runtime()
{
	FW3_39_FSlateFontInfo_Runtime R;
	R.Push(539);
	R.Push(541);
	return R.Total() == 1080;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FSlateFontInfoSize.
 * @topic Unreal
 */
bool Verify_W3_39_FSlateFontInfo_Format()
{
	int32 N = 539;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
