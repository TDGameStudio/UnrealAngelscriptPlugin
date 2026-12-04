/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportUStructDefinition.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportUStructDefinition.
 * @topic MultiModule
 */
namespace NS_MM_3_ImportUStructDef
{
	int32 ExportedValue(int32 V) { return V + 3; }
}
bool Run_MM_3_ImportUStructDef_Export() { return NS_MM_3_ImportUStructDef::ExportedValue(10) == 13; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportUStructDefinition.
 * @topic MultiModule
 */
struct FMM_3_ImportUStructDef_Shared
{
	int32 Key = 3;
	FString Name = "MM_3_ImportUStructDef";
}
bool Run_MM_3_ImportUStructDef_Consume()
{
	FMM_3_ImportUStructDef_Shared S;
	return S.Key == 3 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportUStructDefinition.
 * @topic MultiModule
 */
class UMM_3_ImportUStructDef_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 3;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_3_ImportUStructDef_Class() { return UMM_3_ImportUStructDef_Provider::StaticClass() != nullptr; }
/** @end */
