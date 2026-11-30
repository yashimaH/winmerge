/** 
 * @file  SubstitutionList.cpp
 *
 * @brief Implementation file for SubstitutionList.
 */

#include "pch.h"
#include "SubstitutionList.h"
#include <vector>
#include <Poco/RegularExpression.h>
#include "unicoder.h"

// 機能: 置換文字列中のエスケープシーケンス (\n、\t など) を展開する
static std::string replaceEscapeSequences(const std::string& input)
{
	std::string result;

	for (size_t i = 0; i < input.size(); ++i)
	{
		if (input[i] == '\\')
		{
			if (i + 1 < input.size())
			{
				switch (input[i + 1])
				{
				case 'a':
					result += '\a';
					break;
				case 'b':
					result += '\b';
					break;
				case 'f':
					result += '\f';
					break;
				case 'n':
					result += '\n';
					break;
				case 'r':
					result += '\r';
					break;
				case 't':
					result += '\t';
					break;
				case 'v':
					result += '\v';
					break;
				case 'x':
					if (i + 3 < input.size())
					{
						std::string hexValue = input.substr(i + 2, 2);
						try {
							unsigned int intValue = std::stoul(hexValue, nullptr, 16);
							result += static_cast<char>(intValue);
							i += 2;
						}
						catch (const std::invalid_argument&) {
							result += "\\x";
						}
					}
					else
					{
						result += "\\x";
					}
					break;
				default:
					if (isdigit(input[i + 1]))
						result += '$';
					result += input[i + 1];
					break;
				}
				++i;
			}
		}
		else
		{
			result += input[i];
		}
	}

	return result;
}

// 機能: 置換項目 (正規表現) を作る
SubstitutionItem::SubstitutionItem(const std::string& pattern,
	const std::string& replacement, int regexpCompileOptions)
	: pattern(pattern)
	, replacement(replaceEscapeSequences(replacement))
	, regexpCompileOptions(regexpCompileOptions)
	, regexp(pattern, regexpCompileOptions)
{
}

// 機能: 置換項目を複製する
SubstitutionItem::SubstitutionItem(const SubstitutionItem& other)
	: pattern(other.pattern)
	, replacement(other.replacement)
	, regexpCompileOptions(other.regexpCompileOptions)
	, regexp(other.pattern, other.regexpCompileOptions)
{
}

// 機能: 置換項目を追加する (正規表現オプション指定版)
void SubstitutionList::Add(const std::string& pattern, const std::string& replacement, int regexpCompileOptions)
{
	m_list.emplace_back(pattern, replacement, regexpCompileOptions);
}

// 機能: 置換項目を追加する
void SubstitutionList::Add(
	const std::string& pattern, const std::string& replacement,
	bool caseSensitive, bool matchWholeWordOnly)
{
	int regexpCompileOptions = 
		caseSensitive ? 0 : Poco::RegularExpression::RE_CASELESS;
	std::string rePattern;
	for (auto c: pattern)
	{
		switch (c)
		{
		case '\\': case '.': case '^': case '$': case '|':
		case '[':  case ']': case '(': case ')': case '!':
		case '?': case '*':  case '+': case '{': case '}':
			rePattern.push_back('\\');
			break;
		default:
			break;
		}
		rePattern.push_back(c);
	}
	if (matchWholeWordOnly)
		rePattern = "\\b" + rePattern + "\\b";
	m_list.emplace_back(rePattern, replacement, regexpCompileOptions);
}

// 機能: 文字列に全置換項目を適用した結果を返す
std::string SubstitutionList::Subst(const std::string& subject, int codepage/*=CP_UTF8*/) const
{
	std::string replaced;

	if (codepage != ucr::CP_UTF_8)
	{
		// convert string into UTF-8
		ucr::buffer buf(subject.length() * 2);

		ucr::convert(ucr::NONE, codepage, reinterpret_cast<const unsigned char*>(subject.c_str()),
			subject.length(), ucr::UTF8, ucr::CP_UTF_8, &buf);

		replaced.assign(reinterpret_cast<const char *>(buf.ptr), buf.size);
	}
	else
	{
		replaced = subject;
	}

	for (const auto& item : m_list)
	{
		try
		{
			item.regexp.subst(replaced, item.replacement, Poco::RegularExpression::RE_GLOBAL);
		}
		catch (...)
		{
			// TODO:
		}
	}

	return replaced;
}

// 機能: 全置換項目を削除する
void SubstitutionList::RemoveAllFilters()
{
	m_list.clear();
}

