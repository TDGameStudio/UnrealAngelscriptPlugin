/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionMetaCompactNode.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionMetaCompactNode.
 * @topic Unreal
 */
struct FUF_48_UFunctionMetaCom_Record
{
	UPROPERTY()
	int32 Code = 48;
	UPROPERTY()
	FString Label = "UF_48_UFunctionMetaCom";
}
class UUF_48_UFunctionMetaCom_Host : UObject
{
	UPROPERTY()
	FUF_48_UFunctionMetaCom_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_48_UFunctionMetaCom_Decl()
{
	return UUF_48_UFunctionMetaCom_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionMetaCompactNode.
 * @topic Unreal
 */
class AUF_48_UFunctionMetaCom_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 58;
	UPROPERTY()
	bool bEnabled = true;
	AUF_48_UFunctionMetaCom_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_48_UFunctionMetaCom_CDO()
{
	return AUF_48_UFunctionMetaCom_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionMetaCompactNode.
 * @topic Unreal
 */
struct FUF_48_UFunctionMetaCom_Runtime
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
bool Verify_UF_48_UFunctionMetaCom_Runtime()
{
	FUF_48_UFunctionMetaCom_Runtime R;
	R.Push(48);
	R.Push(50);
	return R.Total() == 98;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionMetaCompactNode.
 * @topic Unreal
 */
bool Verify_UF_48_UFunctionMetaCom_Format()
{
	int32 N = 48;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
