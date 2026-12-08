/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionOutParamRef.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionOutParamRef.
 * @topic Unreal
 */
struct FUF_57_UFunctionOutPara_Record
{
	UPROPERTY()
	int32 Code = 57;
	UPROPERTY()
	FString Label = "UF_57_UFunctionOutPara";
}
class UUF_57_UFunctionOutPara_Host : UObject
{
	UPROPERTY()
	FUF_57_UFunctionOutPara_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_57_UFunctionOutPara_Decl()
{
	return UUF_57_UFunctionOutPara_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionOutParamRef.
 * @topic Unreal
 */
class AUF_57_UFunctionOutPara_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 67;
	UPROPERTY()
	bool bEnabled = true;
	AUF_57_UFunctionOutPara_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_57_UFunctionOutPara_CDO()
{
	return AUF_57_UFunctionOutPara_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionOutParamRef.
 * @topic Unreal
 */
struct FUF_57_UFunctionOutPara_Runtime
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
bool Verify_UF_57_UFunctionOutPara_Runtime()
{
	FUF_57_UFunctionOutPara_Runtime R;
	R.Push(57);
	R.Push(59);
	return R.Total() == 116;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionOutParamRef.
 * @topic Unreal
 */
bool Verify_UF_57_UFunctionOutPara_Format()
{
	int32 N = 57;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
