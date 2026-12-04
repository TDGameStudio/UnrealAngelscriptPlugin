/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_OverloadedFunctionDisambig.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_OverloadedFunctionDisambig.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_15_Nav_Overloaded_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 15;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_OverloadedFunctionDisambig.
 * @topic EditorNavigation
 */
namespace NS_NAV_15_Nav_Overloaded
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 15; }
}
bool Use_NAV_15_Nav_Overloaded() { return NS_NAV_15_Nav_Overloaded::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 22; }
/** @end */
