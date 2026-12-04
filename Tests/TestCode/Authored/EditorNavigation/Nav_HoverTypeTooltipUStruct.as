/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_HoverTypeTooltipUStruct.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_HoverTypeTooltipUStruct.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_17_Nav_HoverTypeT_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 17;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_HoverTypeTooltipUStruct.
 * @topic EditorNavigation
 */
namespace NS_NAV_17_Nav_HoverTypeT
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 17; }
}
bool Use_NAV_17_Nav_HoverTypeT() { return NS_NAV_17_Nav_HoverTypeT::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 24; }
/** @end */
