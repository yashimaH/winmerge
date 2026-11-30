#include "pch.h"
#include "crystallineparser.h"

// 機能: プレーンテキスト の 1 行を構文解析し、色ブロックと次の行へ引き継ぐ状態 (コメント中など) を返す
unsigned
CrystalLineParser::ParseLinePlain (unsigned dwCookie, const tchar_t *pszChars, int nLength, std::vector<TEXTBLOCK>* pBuf)
{
  return 0;
}
