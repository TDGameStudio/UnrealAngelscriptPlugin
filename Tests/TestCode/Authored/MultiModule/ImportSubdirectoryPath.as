/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportSubdirectoryPath.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportSubdirectoryPath.
 * @topic MultiModule
 */
namespace NS_MM_32_ImportSubdirecto
{
	int32 ExportedValue(int32 V) { return V + 32; }
}
bool Run_MM_32_ImportSubdirecto_Export() { return NS_MM_32_ImportSubdirecto::ExportedValue(10) == 42; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportSubdirectoryPath.
 * @topic MultiModule
 */
struct FMM_32_ImportSubdirecto_Shared
{
	int32 Key = 32;
	FString Name = "MM_32_ImportSubdirecto";
}
bool Run_MM_32_ImportSubdirecto_Consume()
{
	FMM_32_ImportSubdirecto_Shared S;
	return S.Key == 32 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportSubdirectoryPath.
 * @topic MultiModule
 */
class UMM_32_ImportSubdirecto_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 32;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_32_ImportSubdirecto_Class() { return UMM_32_ImportSubdirecto_Provider::StaticClass() != nullptr; }
/** @end */
