/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportUEnumDefinition.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportUEnumDefinition.
 * @topic MultiModule
 */
namespace NS_MM_4_ImportUEnumDefin
{
	int32 ExportedValue(int32 V) { return V + 4; }
}
bool Run_MM_4_ImportUEnumDefin_Export() { return NS_MM_4_ImportUEnumDefin::ExportedValue(10) == 14; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportUEnumDefinition.
 * @topic MultiModule
 */
struct FMM_4_ImportUEnumDefin_Shared
{
	int32 Key = 4;
	FString Name = "MM_4_ImportUEnumDefin";
}
bool Run_MM_4_ImportUEnumDefin_Consume()
{
	FMM_4_ImportUEnumDefin_Shared S;
	return S.Key == 4 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportUEnumDefinition.
 * @topic MultiModule
 */
class UMM_4_ImportUEnumDefin_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 4;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_4_ImportUEnumDefin_Class() { return UMM_4_ImportUEnumDefin_Provider::StaticClass() != nullptr; }
/** @end */
