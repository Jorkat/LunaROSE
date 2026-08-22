#include "stdafx.h"
#include "CGameStr.h"


char* CGameStr::ReadString(CFileSystem* pFileSystem, bool bIgnoreWhiteSpace)
{
	char* szStrOut = CStr::GetString();

	bool bGetChar = false;
	bool bInDoubleQuote = false;

	int iReadCnt = 0;
	const int iMaxOut = GetBufferLength() - 1;

	// Read in blocks instead of calling ReadChar() once per character.
	// This function preserves the old parsing behaviour:
	// - quotes are consumed but not copied
	// - whitespace terminates an unquoted token when bIgnoreWhiteSpace == false
	// - leading whitespace is skipped
	// - '\0' terminates the string
	// - unread bytes from the block are seeked back
	const int CHUNK_SIZE = 256;
	char szChunk[CHUNK_SIZE];

	bool bDone = false;

	while (!bDone && iReadCnt < iMaxOut && !pFileSystem->IsEOF())
	{
		int iRead = pFileSystem->Read(szChunk, CHUNK_SIZE);

		if (iRead <= 0)
			break;

		int iPos = 0;

		for (; iPos < iRead && iReadCnt < iMaxOut; ++iPos)
		{
			char cChar = szChunk[iPos];

			if (cChar == '\"')
			{
				bInDoubleQuote = !bInDoubleQuote;
				continue;
			}

			if (cChar == ' ' ||
				cChar == '\t' ||
				cChar == 0x0D ||
				cChar == 0x0A)
			{
				if (!bInDoubleQuote && !bIgnoreWhiteSpace)
				{
					if (bGetChar)
					{
						// Match the old function: the delimiter itself is consumed.
						++iPos;
						bDone = true;
						break;
					}

					// Skip leading whitespace.
					continue;
				}

				if (!bGetChar)
					continue;
			}

			// Null terminator is consumed, just like the old ReadChar loop.
			if (cChar == 0)
			{
				++iPos;
				bDone = true;
				break;
			}

			szStrOut[iReadCnt++] = cChar;
			bGetChar = true;
		}

		// We may have read beyond the end of this token/string.
		// Put all bytes after the consumed delimiter/terminator back.
		if (iPos < iRead)
		{
			pFileSystem->Seek(iPos - iRead, FILE_POS_CUR);
		}

		// Output buffer full: preserve a valid C string.
		if (iReadCnt >= iMaxOut)
			bDone = true;
	}

	szStrOut[iReadCnt] = 0;

	return szStrOut;
}
