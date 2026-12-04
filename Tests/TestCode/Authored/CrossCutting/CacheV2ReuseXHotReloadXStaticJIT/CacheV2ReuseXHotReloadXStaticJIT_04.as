/**
 * @version v1
 * @summary Cross-cutting CacheV2ReuseXHotReloadXStaticJIT orthogonal plane fixture 04.
 * @topic CrossCutting
 * @topic CacheV2ReuseXHotReloadXStaticJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for CacheV2ReuseXHotReloadXStaticJIT_04.
 * @topic CrossCutting
 */
class UCC_139_CacheV2Reu_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 139;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_139_CacheV2Reu_04_V1() { return UCC_139_CacheV2Reu_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for CacheV2ReuseXHotReloadXStaticJIT_04.
 * @topic CrossCutting
 */
class UCC_139_CacheV2Reu_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 149;
	UPROPERTY()
	int32 Offset = 4;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_139_CacheV2Reu_04_V2() { return UCC_139_CacheV2Reu_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for CacheV2ReuseXHotReloadXStaticJIT_04.
 * @topic CrossCutting
 */
class UCC_139_CacheV2Reu_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 159;
	UPROPERTY()
	int32 Offset = 5;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_139_CacheV2Reu_04_V3() { return UCC_139_CacheV2Reu_04_Node::StaticClass() != nullptr; }
/** @end */
