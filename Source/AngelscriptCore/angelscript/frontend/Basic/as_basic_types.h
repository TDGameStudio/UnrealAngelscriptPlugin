/*
   Maintained Unreal AngelScript fork — minimal Core-only typedefs and namespace macros
   compatible with Core/angelscript.h and as_config.h without pulling in runtime/UObject headers.
*/

#pragma once

#include "HAL/Platform.h"

#ifndef BEGIN_AS_NAMESPACE
#ifdef AS_USE_NAMESPACE
#define BEGIN_AS_NAMESPACE namespace AngelScript {
#define END_AS_NAMESPACE }
#define AS_NAMESPACE_QUALIFIER AngelScript::
#else
#define BEGIN_AS_NAMESPACE
#define END_AS_NAMESPACE
#define AS_NAMESPACE_QUALIFIER ::
#endif
#endif

BEGIN_AS_NAMESPACE

typedef signed char    asINT8;
typedef signed short   asINT16;
typedef signed int     asINT32;
typedef unsigned char  asBYTE;
typedef unsigned short asWORD;
typedef unsigned int   asUINT;

#ifdef __LP64__
typedef unsigned int   asDWORD;
typedef unsigned long  asQWORD;
typedef long           asINT64;
#else
typedef unsigned long  asDWORD;
#if defined(_MSC_VER)
typedef unsigned __int64 asQWORD;
typedef signed __int64   asINT64;
#else
typedef unsigned long long asQWORD;
typedef signed long long   asINT64;
#endif
#endif

END_AS_NAMESPACE
