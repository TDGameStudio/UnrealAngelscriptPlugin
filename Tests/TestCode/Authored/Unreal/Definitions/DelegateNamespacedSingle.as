/**
 * @summary Single-cast delegate invoked from namespaced helper functions.
 * @topic Unreal, Definitions, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin namespaced-single-delegate
 * @summary Bind and invoke a single-cast delegate targeting a namespaced function.
 */
DECLARE_DELEGATE_RetVal_OneParam(int32, FNsScoreCompute, int32);

namespace DelNsSingle
{
	int32 DoubleScore(int32 Base)
	{
		return Base * 2;
	}
}

int VerifyGroup()
{
	FNsScoreCompute OnScore;
	OnScore.Bind(DelNsSingle::DoubleScore);
	if (!OnScore.IsBound()) return 1;
	if (OnScore.Execute(21) != 42) return 2;
	OnScore.Clear();
	if (OnScore.IsBound()) return 3;
	return 0;
}
/** @end */
