#include "pch.h"
#include "SyntaxParserRegistry.h"
#include <algorithm>

namespace LangServices
{

// 機能: 構文解析器の登録簿の唯一のインスタンスを返す
SyntaxParserRegistry& SyntaxParserRegistry::GetInstance()
{
	static SyntaxParserRegistry instance;
	return instance;
}

// 機能: 構文解析器の生成器を登録する
void SyntaxParserRegistry::RegisterFactory(ISyntaxParserFactory* factory)
{
	if (factory == nullptr)
		return;
	// Avoid duplicate registrations
	auto it = std::find(m_factories.begin(), m_factories.end(), factory);
	if (it == m_factories.end())
		m_factories.push_back(factory);
}

// 機能: 構文解析器の生成器の登録を解除する
void SyntaxParserRegistry::UnregisterFactory(ISyntaxParserFactory* factory)
{
	auto it = std::find(m_factories.begin(), m_factories.end(), factory);
	if (it != m_factories.end())
		m_factories.erase(it);
}

// 機能: 構文種別に対応する構文解析器を作る
std::shared_ptr<ISyntaxParser> SyntaxParserRegistry::CreateParser(LanguageId type) const
{
	for (ISyntaxParserFactory* f : m_factories)
	{
		if (f == nullptr)
			continue;
		auto parser = f->Create(type);
		if (parser != nullptr)
			return parser;
	}

	return nullptr;
}

}
