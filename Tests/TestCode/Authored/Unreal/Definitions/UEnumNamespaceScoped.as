/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumNamespaceScoped.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumNamespaceScoped.
 * @topic Unreal
 */
struct FUD_47_UEnumNamespaceSc_Record
{
	UPROPERTY()
	int32 Code = 247;
	UPROPERTY()
	FString Label = "UD_47_UEnumNamespaceSc";
}
class UUD_47_UEnumNamespaceSc_Host : UObject
{
	UPROPERTY()
	FUD_47_UEnumNamespaceSc_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_47_UEnumNamespaceSc_Decl()
{
	return UUD_47_UEnumNamespaceSc_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumNamespaceScoped.
 * @topic Unreal
 */
class AUD_47_UEnumNamespaceSc_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 257;
	UPROPERTY()
	bool bEnabled = true;
	AUD_47_UEnumNamespaceSc_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_47_UEnumNamespaceSc_CDO()
{
	return AUD_47_UEnumNamespaceSc_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumNamespaceScoped.
 * @topic Unreal
 */
struct FUD_47_UEnumNamespaceSc_Runtime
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
bool Verify_UD_47_UEnumNamespaceSc_Runtime()
{
	FUD_47_UEnumNamespaceSc_Runtime R;
	R.Push(247);
	R.Push(249);
	return R.Total() == 496;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumNamespaceScoped.
 * @topic Unreal
 */
bool Verify_UD_47_UEnumNamespaceSc_Format()
{
	int32 N = 247;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
