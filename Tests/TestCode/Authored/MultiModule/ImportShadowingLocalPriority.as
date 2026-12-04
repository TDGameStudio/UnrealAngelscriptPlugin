/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportShadowingLocalPriority.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportShadowingLocalPriority.
 * @topic MultiModule
 */
namespace NS_MM_21_ImportShadowingL
{
	int32 ExportedValue(int32 V) { return V + 21; }
}
bool Run_MM_21_ImportShadowingL_Export() { return NS_MM_21_ImportShadowingL::ExportedValue(10) == 31; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportShadowingLocalPriority.
 * @topic MultiModule
 */
struct FMM_21_ImportShadowingL_Shared
{
	int32 Key = 21;
	FString Name = "MM_21_ImportShadowingL";
}
bool Run_MM_21_ImportShadowingL_Consume()
{
	FMM_21_ImportShadowingL_Shared S;
	return S.Key == 21 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportShadowingLocalPriority.
 * @topic MultiModule
 */
class UMM_21_ImportShadowingL_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 21;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_21_ImportShadowingL_Class() { return UMM_21_ImportShadowingL_Provider::StaticClass() != nullptr; }
/** @end */
