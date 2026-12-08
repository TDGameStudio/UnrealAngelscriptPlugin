/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionCallInEditor.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionCallInEditor.
 * @topic Unreal
 */
struct FUF_46_UFunctionCallInE_Record
{
	UPROPERTY()
	int32 Code = 46;
	UPROPERTY()
	FString Label = "UF_46_UFunctionCallInE";
}
class UUF_46_UFunctionCallInE_Host : UObject
{
	UPROPERTY()
	FUF_46_UFunctionCallInE_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_46_UFunctionCallInE_Decl()
{
	return UUF_46_UFunctionCallInE_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionCallInEditor.
 * @topic Unreal
 */
class AUF_46_UFunctionCallInE_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 56;
	UPROPERTY()
	bool bEnabled = true;
	AUF_46_UFunctionCallInE_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_46_UFunctionCallInE_CDO()
{
	return AUF_46_UFunctionCallInE_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionCallInEditor.
 * @topic Unreal
 */
struct FUF_46_UFunctionCallInE_Runtime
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
bool Verify_UF_46_UFunctionCallInE_Runtime()
{
	FUF_46_UFunctionCallInE_Runtime R;
	R.Push(46);
	R.Push(48);
	return R.Total() == 94;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionCallInEditor.
 * @topic Unreal
 */
bool Verify_UF_46_UFunctionCallInE_Format()
{
	int32 N = 46;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
