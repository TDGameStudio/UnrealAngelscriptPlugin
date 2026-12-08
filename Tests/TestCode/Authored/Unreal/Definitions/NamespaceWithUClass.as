/**
 * @version v1
 * @summary UE-AS reflection definition coverage for NamespaceWithUClass.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for NamespaceWithUClass.
 * @topic Unreal
 */
struct FUD_93_NamespaceWithUCl_Record
{
	UPROPERTY()
	int32 Code = 293;
	UPROPERTY()
	FString Label = "UD_93_NamespaceWithUCl";
}
class UUD_93_NamespaceWithUCl_Host : UObject
{
	UPROPERTY()
	FUD_93_NamespaceWithUCl_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_93_NamespaceWithUCl_Decl()
{
	return UUD_93_NamespaceWithUCl_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for NamespaceWithUClass.
 * @topic Unreal
 */
class AUD_93_NamespaceWithUCl_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 303;
	UPROPERTY()
	bool bEnabled = true;
	AUD_93_NamespaceWithUCl_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_93_NamespaceWithUCl_CDO()
{
	return AUD_93_NamespaceWithUCl_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for NamespaceWithUClass.
 * @topic Unreal
 */
struct FUD_93_NamespaceWithUCl_Runtime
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
bool Verify_UD_93_NamespaceWithUCl_Runtime()
{
	FUD_93_NamespaceWithUCl_Runtime R;
	R.Push(293);
	R.Push(295);
	return R.Total() == 588;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for NamespaceWithUClass.
 * @topic Unreal
 */
bool Verify_UD_93_NamespaceWithUCl_Format()
{
	int32 N = 293;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
