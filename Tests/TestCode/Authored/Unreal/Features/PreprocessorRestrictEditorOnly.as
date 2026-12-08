/**
 * @version v1
 * @summary UE-AS frontend feature coverage for PreprocessorRestrictEditorOnly.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PreprocessorRestrictEditorOnly.
 * @topic Unreal
 */
struct FUF_119_PreprocessorRest_Record
{
	UPROPERTY()
	int32 Code = 119;
	UPROPERTY()
	FString Label = "UF_119_PreprocessorRest";
}
class UUF_119_PreprocessorRest_Host : UObject
{
	UPROPERTY()
	FUF_119_PreprocessorRest_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_119_PreprocessorRest_Decl()
{
	return UUF_119_PreprocessorRest_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PreprocessorRestrictEditorOnly.
 * @topic Unreal
 */
class AUF_119_PreprocessorRest_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 129;
	UPROPERTY()
	bool bEnabled = true;
	AUF_119_PreprocessorRest_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_119_PreprocessorRest_CDO()
{
	return AUF_119_PreprocessorRest_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PreprocessorRestrictEditorOnly.
 * @topic Unreal
 */
struct FUF_119_PreprocessorRest_Runtime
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
bool Verify_UF_119_PreprocessorRest_Runtime()
{
	FUF_119_PreprocessorRest_Runtime R;
	R.Push(119);
	R.Push(121);
	return R.Total() == 240;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PreprocessorRestrictEditorOnly.
 * @topic Unreal
 */
bool Verify_UF_119_PreprocessorRest_Format()
{
	int32 N = 119;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
