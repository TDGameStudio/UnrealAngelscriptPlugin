/*
   AngelCode Scripting Library
   Copyright (c) 2003-2014 Andreas Jonsson

   This software is provided 'as-is', without any express or implied 
   warranty. In no event will the authors be held liable for any 
   damages arising from the use of this software.

   Permission is granted to anyone to use this software for any 
   purpose, including commercial applications, and to alter it and 
   redistribute it freely, subject to the following restrictions:

   1. The origin of this software must not be misrepresented; you 
      must not claim that you wrote the original software. If you use
      this software in a product, an acknowledgment in the product 
      documentation would be appreciated but is not required.

   2. Altered source versions must be plainly marked as such, and 
      must not be misrepresented as being the original software.

   3. This notice may not be removed or altered from any source 
      distribution.

   The original version of this library can be located at:
   http://www.angelcode.com/angelscript/

   Andreas Jonsson
   andreas@angelcode.com
*/

// This class has been designed to be easy to use, but not necessarily efficiency.
// It doesn't use shared string memory, or reference counting. It keeps track of
// string length, memory size. It also makes sure that the string is null-terminated.

#ifndef AS_STRING_H
#define AS_STRING_H

#include <stdio.h>
#include <string.h>
#include "HAL/Platform.h"
#include "Misc/Crc.h"

//[UE++]: Rename export macro to match the runtime module rename.
class ANGELSCRIPTCORE_API asCString
//[UE--]
{
public:
	asCString();
	~asCString();

#ifdef AS_CAN_USE_CPP11
	//asCString(asCString &&str);
	//asCString &operator =(asCString &&);
#endif // c++11

	asCString(const asCString &);
	asCString(const char *);
	asCString(const char *, size_t length);
	explicit asCString(char);

	void   Allocate(size_t len, bool keepData);
	void   SetLength(size_t len);
	size_t GetLength() const;

	void Clear();

	void Concatenate(const char *str, size_t length);
	asCString &operator +=(const asCString &);
	asCString &operator +=(const char *);
	asCString &operator +=(char);

	void Assign(const char *str, size_t length);
	asCString &operator =(const asCString &);
	asCString &operator =(const char *);
	asCString &operator =(char);

	asCString SubString(size_t start, size_t length = (size_t)(-1)) const;

	int FindLast(const char *str, int *count = 0) const;

	bool StartsWith(const char *str) const;
	bool EndsWith(const char *str) const;

	size_t Format(const char *fmt, ...);

	bool Equals(const char* str) const;
	bool Equals(const char* str, size_t length) const;
	bool Equals(const asCString &str) const;
	bool Equals_CaseInsensitive(const asCString &str) const;

	int Compare(const char *str) const;
	int Compare(const asCString &str) const;
	int Compare(const char *str, size_t length) const;

	char *AddressOf();
	const char *AddressOf() const;
	char &operator [](size_t index);
	const char &operator[](size_t index) const;
	size_t RecalculateLength();

	int32 LevenshteinDistance(const asCString& other);

	static char RemoveCase(char Char)
	{
		return (char)((unsigned char)(Char) - (((unsigned int)(Char) - 'a' < 26u) << 5));
	}

	friend uint32 GetTypeHash(const asCString& S)
	{
		uint32 CRC = ~0u;
		const char* Data = S.AddressOf();
		const int32 Length = static_cast<int32>(S.GetLength());
		for (int32 Index = 0; Index < Length; ++Index)
		{
			const uint32 V = CRC ^ static_cast<uint8>(RemoveCase(Data[Index]));
			CRC =
				FCrc::CRCTablesSB8[3][ V        & 0xFF] ^
				FCrc::CRCTablesSB8[2][(V >>  8) & 0xFF] ^
				FCrc::CRCTablesSB8[1][(V >> 16) & 0xFF] ^
				FCrc::CRCTablesSB8[0][ V >> 24        ];
		}
		return ~CRC;
	}

protected:
	unsigned int length;
	union
	{
		char *dynamic;
		char local[12];
	};
};

// Helper functions

//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API bool operator ==(const asCString &, const asCString &);
//[UE--]
//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API bool operator !=(const asCString &, const asCString &);
//[UE--]

//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API bool operator ==(const asCString &, const char *);
//[UE--]
//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API bool operator !=(const asCString &, const char *);
//[UE--]

//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API bool operator ==(const char *, const asCString &);
//[UE--]
//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API bool operator !=(const char *, const asCString &);
//[UE--]

//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API bool operator <(const asCString &, const asCString &);
//[UE--]

//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API asCString operator +(const asCString &, const char *);
//[UE--]
//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API asCString operator +(const char *, const asCString &);
//[UE--]
//[UE++]: Rename export macro to match the runtime module rename.
ANGELSCRIPTCORE_API asCString operator +(const asCString &, const asCString &);
//[UE--]

// a wrapper for using the pointer of asCString in asCMap
//[UE++]: Export string-pointer internals for the AngelscriptTest module without changing layout.
class ANGELSCRIPTCORE_API asCStringPointer
//[UE--]
{
public:
	asCStringPointer();
	asCStringPointer(const char *str, size_t len);
	asCStringPointer(asCString *cstr);

	const char *AddressOf() const;
	size_t GetLength() const;

	bool operator==(const asCStringPointer& other) const;
	bool operator<(const asCStringPointer& other) const;

private:
	// Either string/length or cstring is stored
	const char *string;
	size_t      length;
	asCString  *cstring;
};

#endif
