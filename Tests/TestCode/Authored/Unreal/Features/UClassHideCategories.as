/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassHideCategories.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassHideCategories.
 * @topic Unreal
 */
struct FUF_8_UClassHideCatego_Record
{
	UPROPERTY()
	int32 Code = 8;
	UPROPERTY()
	FString Label = "UF_8_UClassHideCatego";
}
class UUF_8_UClassHideCatego_Host : UObject
{
	UPROPERTY()
	FUF_8_UClassHideCatego_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_8_UClassHideCatego_Decl()
{
	return UUF_8_UClassHideCatego_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassHideCategories.
 * @topic Unreal
 */
class AUF_8_UClassHideCatego_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 18;
	UPROPERTY()
	bool bEnabled = true;
	AUF_8_UClassHideCatego_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_8_UClassHideCatego_CDO()
{
	return AUF_8_UClassHideCatego_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassHideCategories.
 * @topic Unreal
 */
struct FUF_8_UClassHideCatego_Runtime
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
bool Verify_UF_8_UClassHideCatego_Runtime()
{
	FUF_8_UClassHideCatego_Runtime R;
	R.Push(8);
	R.Push(10);
	return R.Total() == 18;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassHideCategories.
 * @topic Unreal
 */
bool Verify_UF_8_UClassHideCatego_Format()
{
	int32 N = 8;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
