/**
 * @file  coretools.cpp
 *
 * @brief Common routines
 *
 */

#include "pch.h"
#include "coretools.h"

// 機能: 文字が改行文字かを判定する
static bool iseolch(char ch)
{
	return ch == '\n' || ch == '\r';
}

// 機能: 改行を除いた行の長さを返す
size_t linelen(const char *string, size_t maxlen)
{
	const char *q = string + maxlen;
	do
	{
		maxlen = q - string;
	} while (maxlen && iseolch(*--q));
	return maxlen;
}
