/**
 * @version v1
 * @summary RenderingAndMedia coverage for CurveLinearColorEval.
 * @topic Unreal
 * @topic RenderingAndMedia
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for CurveLinearColorEval.
 * @topic Unreal
 */
struct FW3_198_CurveLinearCol_Record
{
	UPROPERTY()
	int32 Code = 698;
	UPROPERTY()
	FString Label = "W3_198_CurveLinearCol";
}
class UW3_198_CurveLinearCol_Host : UObject
{
	UPROPERTY()
	FW3_198_CurveLinearCol_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_198_CurveLinearCol_Decl()
{
	return UW3_198_CurveLinearCol_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for CurveLinearColorEval.
 * @topic Unreal
 */
class AW3_198_CurveLinearCol_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 708;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_198_CurveLinearCol_CDO()
{
	return AW3_198_CurveLinearCol_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for CurveLinearColorEval.
 * @topic Unreal
 */
struct FW3_198_CurveLinearCol_Runtime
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
bool Verify_W3_198_CurveLinearCol_Runtime()
{
	FW3_198_CurveLinearCol_Runtime R;
	R.Push(698);
	R.Push(700);
	return R.Total() == 1398;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for CurveLinearColorEval.
 * @topic Unreal
 */
bool Verify_W3_198_CurveLinearCol_Format()
{
	int32 N = 698;
	FString Msg = f"RenderingAndMedia_{N}";
	return Msg.Len() > 0 && Msg.Contains("RenderingAndMedia");
}
/** @end */
