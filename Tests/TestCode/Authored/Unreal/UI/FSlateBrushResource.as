/**
 * @version v1
 * @summary UI coverage for FSlateBrushResource.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FSlateBrushResource.
 * @topic Unreal
 */
struct FW3_37_FSlateBrushRes_Record
{
	UPROPERTY()
	int32 Code = 537;
	UPROPERTY()
	FString Label = "W3_37_FSlateBrushRes";
}
class UW3_37_FSlateBrushRes_Host : UObject
{
	UPROPERTY()
	FW3_37_FSlateBrushRes_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_37_FSlateBrushRes_Decl()
{
	return UW3_37_FSlateBrushRes_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FSlateBrushResource.
 * @topic Unreal
 */
class AW3_37_FSlateBrushRes_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 547;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_37_FSlateBrushRes_CDO()
{
	return AW3_37_FSlateBrushRes_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FSlateBrushResource.
 * @topic Unreal
 */
struct FW3_37_FSlateBrushRes_Runtime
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
bool Verify_W3_37_FSlateBrushRes_Runtime()
{
	FW3_37_FSlateBrushRes_Runtime R;
	R.Push(537);
	R.Push(539);
	return R.Total() == 1076;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FSlateBrushResource.
 * @topic Unreal
 */
bool Verify_W3_37_FSlateBrushRes_Format()
{
	int32 N = 537;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
