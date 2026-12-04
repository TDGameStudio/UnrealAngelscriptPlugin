/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_GlobalVariableLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_GlobalVariableLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_13_Nav_GlobalVari_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 13;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_GlobalVariableLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_13_Nav_GlobalVari
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 13; }
}
bool Use_NAV_13_Nav_GlobalVari() { return NS_NAV_13_Nav_GlobalVari::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 20; }
/** @end */
