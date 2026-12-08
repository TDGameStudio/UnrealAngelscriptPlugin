/**
 * @version v1
 * @summary UE-AS reflection definition coverage for NamespaceWithFreeFunctions.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for NamespaceWithFreeFunctions.
 * @topic Unreal
 */
struct FUD_96_NamespaceWithFre_Record
{
	UPROPERTY()
	int32 Code = 296;
	UPROPERTY()
	FString Label = "UD_96_NamespaceWithFre";
}
class UUD_96_NamespaceWithFre_Host : UObject
{
	UPROPERTY()
	FUD_96_NamespaceWithFre_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_96_NamespaceWithFre_Decl()
{
	return UUD_96_NamespaceWithFre_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for NamespaceWithFreeFunctions.
 * @topic Unreal
 */
class AUD_96_NamespaceWithFre_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 306;
	UPROPERTY()
	bool bEnabled = true;
	AUD_96_NamespaceWithFre_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_96_NamespaceWithFre_CDO()
{
	return AUD_96_NamespaceWithFre_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for NamespaceWithFreeFunctions.
 * @topic Unreal
 */
struct FUD_96_NamespaceWithFre_Runtime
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
bool Verify_UD_96_NamespaceWithFre_Runtime()
{
	FUD_96_NamespaceWithFre_Runtime R;
	R.Push(296);
	R.Push(298);
	return R.Total() == 594;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for NamespaceWithFreeFunctions.
 * @topic Unreal
 */
bool Verify_UD_96_NamespaceWithFre_Format()
{
	int32 N = 296;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
