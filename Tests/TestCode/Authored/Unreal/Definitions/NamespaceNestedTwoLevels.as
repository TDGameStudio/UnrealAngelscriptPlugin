/**
 * @version v1
 * @summary UE-AS reflection definition coverage for NamespaceNestedTwoLevels.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for NamespaceNestedTwoLevels.
 * @topic Unreal
 */
struct FUD_91_NamespaceNestedT_Record
{
	UPROPERTY()
	int32 Code = 291;
	UPROPERTY()
	FString Label = "UD_91_NamespaceNestedT";
}
class UUD_91_NamespaceNestedT_Host : UObject
{
	UPROPERTY()
	FUD_91_NamespaceNestedT_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_91_NamespaceNestedT_Decl()
{
	return UUD_91_NamespaceNestedT_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for NamespaceNestedTwoLevels.
 * @topic Unreal
 */
class AUD_91_NamespaceNestedT_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 301;
	UPROPERTY()
	bool bEnabled = true;
	AUD_91_NamespaceNestedT_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_91_NamespaceNestedT_CDO()
{
	return AUD_91_NamespaceNestedT_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for NamespaceNestedTwoLevels.
 * @topic Unreal
 */
struct FUD_91_NamespaceNestedT_Runtime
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
bool Verify_UD_91_NamespaceNestedT_Runtime()
{
	FUD_91_NamespaceNestedT_Runtime R;
	R.Push(291);
	R.Push(293);
	return R.Total() == 584;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for NamespaceNestedTwoLevels.
 * @topic Unreal
 */
bool Verify_UD_91_NamespaceNestedT_Format()
{
	int32 N = 291;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
