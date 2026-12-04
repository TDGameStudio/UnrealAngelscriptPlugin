/**
 * @version v1
 * @summary Line-level code coverage tracking for LineCov_IfFalseBranchOnly.
 * @topic CodeCoverage
 */
/**
 * @begin branch-points
 * @summary Annotated branch coverage points for LineCov_IfFalseBranchOnly.
 * @topic CodeCoverage
 */
int32 COV_3_LineCov_IfFalseB_Branch(bool bTakeTrue)
{
	int32 /** @point cov_entry */Result = 3;
	if (bTakeTrue)
	{
		/** @point cov_true */Result += 10;
	}
	else
	{
		/** @point cov_false */Result -= 5;
	}
	return /** @point cov_exit */Result;
}
/** @end */
/**
 * @begin loop-points
 * @summary Annotated loop coverage points for LineCov_IfFalseBranchOnly.
 * @topic CodeCoverage
 */
int32 COV_3_LineCov_IfFalseB_Loop(int32 Count)
{
	int32 /** @point cov_loop_init */Total = 0;
	for (int32 I = 0; I < Count; ++I)
	{
		/** @point cov_loop_body */Total += I + 3;
	}
	return /** @point cov_loop_ret */Total;
}
/** @end */
