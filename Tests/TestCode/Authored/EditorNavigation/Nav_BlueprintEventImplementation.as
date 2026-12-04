/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_BlueprintEventImplementation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_BlueprintEventImplementation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_10_Nav_BlueprintE_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 10;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_BlueprintEventImplementation.
 * @topic EditorNavigation
 */
namespace NS_NAV_10_Nav_BlueprintE
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 10; }
}
bool Use_NAV_10_Nav_BlueprintE() { return NS_NAV_10_Nav_BlueprintE::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 17; }
/** @end */
