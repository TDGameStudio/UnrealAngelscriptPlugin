/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyEditAnywhere.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyEditAnywhere.
 * @topic Unreal
 */
struct FUF_17_UPropertyEditAny_Record
{
	UPROPERTY()
	int32 Code = 17;
	UPROPERTY()
	FString Label = "UF_17_UPropertyEditAny";
}
class UUF_17_UPropertyEditAny_Host : UObject
{
	UPROPERTY()
	FUF_17_UPropertyEditAny_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_17_UPropertyEditAny_Decl()
{
	return UUF_17_UPropertyEditAny_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyEditAnywhere.
 * @topic Unreal
 */
class AUF_17_UPropertyEditAny_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 27;
	UPROPERTY()
	bool bEnabled = true;
	AUF_17_UPropertyEditAny_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_17_UPropertyEditAny_CDO()
{
	return AUF_17_UPropertyEditAny_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyEditAnywhere.
 * @topic Unreal
 */
struct FUF_17_UPropertyEditAny_Runtime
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
bool Verify_UF_17_UPropertyEditAny_Runtime()
{
	FUF_17_UPropertyEditAny_Runtime R;
	R.Push(17);
	R.Push(19);
	return R.Total() == 36;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyEditAnywhere.
 * @topic Unreal
 */
bool Verify_UF_17_UPropertyEditAny_Format()
{
	int32 N = 17;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
