/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_HoverParamTooltip.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_HoverParamTooltip.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_18_Nav_HoverParam_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 18;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_HoverParamTooltip.
 * @topic EditorNavigation
 */
namespace NS_NAV_18_Nav_HoverParam
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 18; }
}
bool Use_NAV_18_Nav_HoverParam() { return NS_NAV_18_Nav_HoverParam::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 25; }
/** @end */
