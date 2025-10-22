#pragma once

#include<vector>
#include<string>
#include<unordered_map>
#include"TopDefine.h"
#include<iostream>
#include<map>

using namespace std;

enum LexState
{
	LEXSTART,
	NUM,
	OP,
	LINECOM, // 行注释
	BLOCKCOM,// 块注释
	SYMBOL,  // 标识符（关键字和ID)，在语法语义阶段区分
	LEXERR,
	LEXEND
};

class LexicalAnalyzer
{
public:
	LexicalAnalyzer();
	~LexicalAnalyzer();
public:
	int idx; // 当前字符的下标
	int curLine; // 当前行数
	enum LexState lexState;

	string lexResFName; // 词法分析结果文件
	string lexStr; // 源代码转换得到的字符串


	// int symNum; // 符号计数
	vector<string> lexSymTable; // 标识符表
	//map<int,string> nameTable; // 表
public:
	Token getLexToken();
	bool  isEPSToken(const Token& t);


};