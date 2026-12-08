/**
 * @version v1
 * @summary UE-AS reflection definition coverage for NamespaceCrossRefTypes.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for NamespaceCrossRefTypes.
 * @topic Unreal
 */
struct FUD_98_NamespaceCrossRe_Record
{
	UPROPERTY()
	int32 Code = 298;
	UPROPERTY()
	FString Label = "UD_98_NamespaceCrossRe";
}
class UUD_98_NamespaceCrossRe_Host : UObject
{
	UPROPERTY()
	FUD_98_NamespaceCrossRe_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_98_NamespaceCrossRe_Decl()
{
	return UUD_98_NamespaceCrossRe_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for NamespaceCrossRefTypes.
 * @topic Unreal
 */
class AUD_98_NamespaceCrossRe_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 308;
	UPROPERTY()
	bool bEnabled = true;
	AUD_98_NamespaceCrossRe_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_98_NamespaceCrossRe_CDO()
{
	return AUD_98_NamespaceCrossRe_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for NamespaceCrossRefTypes.
 * @topic Unreal
 */
struct FUD_98_NamespaceCrossRe_Runtime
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
bool Verify_UD_98_NamespaceCrossRe_Runtime()
{
	FUD_98_NamespaceCrossRe_Runtime R;
	R.Push(298);
	R.Push(300);
	return R.Total() == 598;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for NamespaceCrossRefTypes.
 * @topic Unreal
 */
bool Verify_UD_98_NamespaceCrossRe_Format()
{
	int32 N = 298;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
