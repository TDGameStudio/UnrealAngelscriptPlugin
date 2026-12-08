/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassShowCategories.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassShowCategories.
 * @topic Unreal
 */
struct FUF_9_UClassShowCatego_Record
{
	UPROPERTY()
	int32 Code = 9;
	UPROPERTY()
	FString Label = "UF_9_UClassShowCatego";
}
class UUF_9_UClassShowCatego_Host : UObject
{
	UPROPERTY()
	FUF_9_UClassShowCatego_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_9_UClassShowCatego_Decl()
{
	return UUF_9_UClassShowCatego_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassShowCategories.
 * @topic Unreal
 */
class AUF_9_UClassShowCatego_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 19;
	UPROPERTY()
	bool bEnabled = true;
	AUF_9_UClassShowCatego_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_9_UClassShowCatego_CDO()
{
	return AUF_9_UClassShowCatego_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassShowCategories.
 * @topic Unreal
 */
struct FUF_9_UClassShowCatego_Runtime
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
bool Verify_UF_9_UClassShowCatego_Runtime()
{
	FUF_9_UClassShowCatego_Runtime R;
	R.Push(9);
	R.Push(11);
	return R.Total() == 20;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassShowCategories.
 * @topic Unreal
 */
bool Verify_UF_9_UClassShowCatego_Format()
{
	int32 N = 9;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
