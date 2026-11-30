/** 
 * @file  string_util.cpp
 *
 * @brief Char classification routines implementations.
 */

#include "pch.h"
#include "string_util.h"

static wint_t normch(wint_t c);

// Convert any negative inputs to negative char equivalents
// This is aimed at correcting any chars mistakenly 
// sign-extended to negative ints.
// This is ok for the UNICODE build because UCS-2LE code bytes
// do not extend as high as 2Gig (actually even full Unicode
// codepoints don't extend that high).
// 機能: 符号拡張された負の文字値を補正する
static wint_t normch(wint_t c)
{
#ifdef _UNICODE
  return (unsigned short)(short)c;
#else
  return (unsigned char)(char)c;
#endif
}

/** @brief Return nonzero if input is outside ASCII or is underline. */
// 機能: ASCII 外または下線かを判定する
int xisspecial(wint_t c)
{
  return normch(c) > (unsigned) _T('\x7f') || c == _T('_');
}

/**
 * @brief Return non-zero if input is alphabetic or "special" (see xisspecial).
 * Also converts any negative inputs to negative char equivalents (see normch).
 */
// 機能: 英字 (または特殊文字) かを判定する
int xisalpha(wint_t c)
{
  return tc::istalpha(normch(c)) || xisspecial(normch(c));
}

/**
 * @brief Return non-zero if input is alphanumeric or "special" (see xisspecial).
 * Also converts any negative inputs to negative char equivalents (see normch).
 */
// 機能: 英数字 (または特殊文字) かを判定する
int xisalnum(wint_t c)
{
  return tc::istalnum(normch(c)) || xisspecial(normch(c));
}

/**
 * @brief Return non-zero if input character is a space.
 * Also converts any negative inputs to negative char equivalents (see normch).
 */
// 機能: 空白文字かを判定する
int xisspace(wint_t c)
{
  return tc::istspace(normch(c));
}

// 機能: マルチバイト文字の後続バイトかを判定する
bool IsMBSTrail (const tchar_t* pszChars, int nCol)
{
#ifdef _UNICODE
  const wchar_t *current = pszChars + nCol;
  if (*current >= 0xDC00 && *current <= 0xDFFF) // surrogate pair 
    return true;
  return false;
#else // _UNICODE
  const unsigned char *string = (const unsigned char *) pszChars;
  const unsigned char *current = string + nCol;
  if (_ismbstrail (string, current) < 0)
    return true;
  return false;
#endif // _UNICODE
}
