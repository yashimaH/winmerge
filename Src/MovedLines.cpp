/** 
 * @file  MovedLines.cpp
 *
 * @brief Implementation of MovedLines class.
 */

#include "pch.h"
#include "MovedLines.h"

/**
 * @brief clear the lists of moved blocks.
 */
// 機能: 移動ブロックの対応表を空にする
void MovedLines::Clear()
{
	m_moved0.clear();
	m_moved1.clear();
}

/**
 * @brief Add moved block to the list.
 * @param [in] side1 First side we are mapping.
 * @param [in] line1 Linenumber in side first side.
 * @param [in] line2 Linenumber in second side.
 */
// 機能: 移動した行の対応を追加する
void MovedLines::Add(SIDE side1, unsigned line1,	unsigned line2)
{
	MovedLinesMap *list;
	if (side1 == SIDE::LEFT)
		list = &m_moved0;
	else
		list = &m_moved1;

	(*list)[line1] = line2;
}

/**
 * @brief Check if line is in moved block.
 * @param [in] line Linenumber to check.
 * @param [in] side Side of the linenumber.
 */
// 機能: 行が移動ブロックに含まれる場合、相手側の行番号を返す
int MovedLines::LineInBlock(unsigned line, SIDE side) const
{
	if (side == SIDE::LEFT)
		return SecondSideInMovedBlock(line);
	else
		return FirstSideInMovedBlock(line);
}

/**
 * @brief Get right->left info for a moved line (real line number)
 */
// 機能: 2 番目の側の行に対応する 1 番目の側の行番号を返す
int MovedLines::FirstSideInMovedBlock(unsigned secondSideLine) const
{
	MovedLinesMap::const_iterator iter;
	iter = m_moved1.find(secondSideLine);
	if (iter != m_moved1.end())
		return iter->second;
	else
		return -1;
}

/**
 * @brief Get left->right info for a moved line (real line number)
 */
// 機能: 1 番目の側の行に対応する 2 番目の側の行番号を返す
int MovedLines::SecondSideInMovedBlock(unsigned firstSideLine) const
{
	MovedLinesMap::const_iterator iter;
	iter = m_moved0.find(firstSideLine);
	if (iter != m_moved0.end())
		return iter->second;
	else
		return -1;
}
