/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportDelegateSignature.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportDelegateSignature.
 * @topic MultiModule
 */
namespace NS_MM_9_ImportDelegateSi
{
	int32 ExportedValue(int32 V) { return V + 9; }
}
bool Run_MM_9_ImportDelegateSi_Export() { return NS_MM_9_ImportDelegateSi::ExportedValue(10) == 19; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportDelegateSignature.
 * @topic MultiModule
 */
struct FMM_9_ImportDelegateSi_Shared
{
	int32 Key = 9;
	FString Name = "MM_9_ImportDelegateSi";
}
bool Run_MM_9_ImportDelegateSi_Consume()
{
	FMM_9_ImportDelegateSi_Shared S;
	return S.Key == 9 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportDelegateSignature.
 * @topic MultiModule
 */
class UMM_9_ImportDelegateSi_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 9;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_9_ImportDelegateSi_Class() { return UMM_9_ImportDelegateSi_Provider::StaticClass() != nullptr; }
/** @end */
