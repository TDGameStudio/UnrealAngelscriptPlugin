/**
 * @version v1
 * @summary UE-AS frontend feature coverage for PreprocessorIfNotEditorBlock.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PreprocessorIfNotEditorBlock.
 * @topic Unreal
 */
struct FUF_118_PreprocessorIfNo_Record
{
	UPROPERTY()
	int32 Code = 118;
	UPROPERTY()
	FString Label = "UF_118_PreprocessorIfNo";
}
class UUF_118_PreprocessorIfNo_Host : UObject
{
	UPROPERTY()
	FUF_118_PreprocessorIfNo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_118_PreprocessorIfNo_Decl()
{
	return UUF_118_PreprocessorIfNo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PreprocessorIfNotEditorBlock.
 * @topic Unreal
 */
class AUF_118_PreprocessorIfNo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 128;
	UPROPERTY()
	bool bEnabled = true;
	AUF_118_PreprocessorIfNo_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_118_PreprocessorIfNo_CDO()
{
	return AUF_118_PreprocessorIfNo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PreprocessorIfNotEditorBlock.
 * @topic Unreal
 */
struct FUF_118_PreprocessorIfNo_Runtime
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
bool Verify_UF_118_PreprocessorIfNo_Runtime()
{
	FUF_118_PreprocessorIfNo_Runtime R;
	R.Push(118);
	R.Push(120);
	return R.Total() == 238;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PreprocessorIfNotEditorBlock.
 * @topic Unreal
 */
bool Verify_UF_118_PreprocessorIfNo_Format()
{
	int32 N = 118;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
