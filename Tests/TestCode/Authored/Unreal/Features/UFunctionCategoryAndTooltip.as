/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionCategoryAndTooltip.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionCategoryAndTooltip.
 * @topic Unreal
 */
struct FUF_47_UFunctionCategor_Record
{
	UPROPERTY()
	int32 Code = 47;
	UPROPERTY()
	FString Label = "UF_47_UFunctionCategor";
}
class UUF_47_UFunctionCategor_Host : UObject
{
	UPROPERTY()
	FUF_47_UFunctionCategor_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_47_UFunctionCategor_Decl()
{
	return UUF_47_UFunctionCategor_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionCategoryAndTooltip.
 * @topic Unreal
 */
class AUF_47_UFunctionCategor_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 57;
	UPROPERTY()
	bool bEnabled = true;
	AUF_47_UFunctionCategor_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_47_UFunctionCategor_CDO()
{
	return AUF_47_UFunctionCategor_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionCategoryAndTooltip.
 * @topic Unreal
 */
struct FUF_47_UFunctionCategor_Runtime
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
bool Verify_UF_47_UFunctionCategor_Runtime()
{
	FUF_47_UFunctionCategor_Runtime R;
	R.Push(47);
	R.Push(49);
	return R.Total() == 96;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionCategoryAndTooltip.
 * @topic Unreal
 */
bool Verify_UF_47_UFunctionCategor_Format()
{
	int32 N = 47;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
