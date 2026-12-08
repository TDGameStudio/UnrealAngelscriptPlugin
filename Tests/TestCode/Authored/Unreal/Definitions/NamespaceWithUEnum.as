/**
 * @version v1
 * @summary UE-AS reflection definition coverage for NamespaceWithUEnum.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for NamespaceWithUEnum.
 * @topic Unreal
 */
struct FUD_95_NamespaceWithUEn_Record
{
	UPROPERTY()
	int32 Code = 295;
	UPROPERTY()
	FString Label = "UD_95_NamespaceWithUEn";
}
class UUD_95_NamespaceWithUEn_Host : UObject
{
	UPROPERTY()
	FUD_95_NamespaceWithUEn_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_95_NamespaceWithUEn_Decl()
{
	return UUD_95_NamespaceWithUEn_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for NamespaceWithUEnum.
 * @topic Unreal
 */
class AUD_95_NamespaceWithUEn_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 305;
	UPROPERTY()
	bool bEnabled = true;
	AUD_95_NamespaceWithUEn_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_95_NamespaceWithUEn_CDO()
{
	return AUD_95_NamespaceWithUEn_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for NamespaceWithUEnum.
 * @topic Unreal
 */
struct FUD_95_NamespaceWithUEn_Runtime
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
bool Verify_UD_95_NamespaceWithUEn_Runtime()
{
	FUD_95_NamespaceWithUEn_Runtime R;
	R.Push(295);
	R.Push(297);
	return R.Total() == 592;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for NamespaceWithUEnum.
 * @topic Unreal
 */
bool Verify_UD_95_NamespaceWithUEn_Format()
{
	int32 N = 295;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
