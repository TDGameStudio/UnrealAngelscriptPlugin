/**
 * @summary Inner-scope names that shadow outer namespace names.
 * @topic Language, Namespace, CoreHost, Positive, JIT
 */

/**
 * @begin shadowing
 * @summary A local that shadows a namespace function of the same name.
 */
namespace Game
{
	int Score()
	{
		return 10;
	}
}

int ShadowedLocal()
{
	int Score = 1;
	return Score + Game::Score();
}
/** @end */

/**
 * @begin parameter-shadows-namespace
 * @summary A parameter name shadows a namespace function.
 */
namespace Game
{
	int Score()
	{
		return 10;
	}
}

int UseShadow(int Score)
{
	return Score + Game::Score();
}
/** @end */

/**
 * @begin inner-block-shadows-local
 * @summary An inner block local shadows an outer local.
 */
int InnerShadow()
{
	int Score = 1;
	{
		int Score = 2;
		return Score;
	}
}
/** @end */

/**
 * @begin function-shadows-namespace-function
 * @summary A global function shares a name with a namespace function.
 */
namespace Game
{
	int Score()
	{
		return 10;
	}
}

int Score()
{
	return 1;
}

int UseBoth()
{
	return Score() + Game::Score();
}
/** @end */

/**
 * @begin local-shadows-namespace-const
 * @summary A local variable shadows a namespace constant of the same name.
 */
namespace Game
{
	const int Score = 10;
}

int UseShadowedConst()
{
	int Score = 1;
	return Score + Game::Score;
}
/** @end */
