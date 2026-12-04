/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportAliasedNamespaceLookup.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportAliasedNamespaceLookup.
 * @topic MultiModule
 */
namespace NS_MM_22_ImportAliasedNam
{
	int32 ExportedValue(int32 V) { return V + 22; }
}
bool Run_MM_22_ImportAliasedNam_Export() { return NS_MM_22_ImportAliasedNam::ExportedValue(10) == 32; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportAliasedNamespaceLookup.
 * @topic MultiModule
 */
struct FMM_22_ImportAliasedNam_Shared
{
	int32 Key = 22;
	FString Name = "MM_22_ImportAliasedNam";
}
bool Run_MM_22_ImportAliasedNam_Consume()
{
	FMM_22_ImportAliasedNam_Shared S;
	return S.Key == 22 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportAliasedNamespaceLookup.
 * @topic MultiModule
 */
class UMM_22_ImportAliasedNam_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 22;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_22_ImportAliasedNam_Class() { return UMM_22_ImportAliasedNam_Provider::StaticClass() != nullptr; }
/** @end */
