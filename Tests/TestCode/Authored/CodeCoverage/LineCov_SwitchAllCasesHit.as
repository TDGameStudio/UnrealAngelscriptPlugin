/**
 * @version v1
 * @summary Line-level code coverage tracking for LineCov_SwitchAllCasesHit.
 * @topic CodeCoverage
 */
/**
 * @begin branch-points
 * @summary Annotated branch coverage points for LineCov_SwitchAllCasesHit.
 * @topic CodeCoverage
 */
int32 COV_6_LineCov_SwitchAl_Branch(bool bTakeTrue)
{
	int32 /** @point cov_entry */Result = 6;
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
 * @summary Annotated loop coverage points for LineCov_SwitchAllCasesHit.
 * @topic CodeCoverage
 */
int32 COV_6_LineCov_SwitchAl_Loop(int32 Count)
{
	int32 /** @point cov_loop_init */Total = 0;
	for (int32 I = 0; I < Count; ++I)
	{
		/** @point cov_loop_body */Total += I + 6;
	}
	return /** @point cov_loop_ret */Total;
}
/** @end */
