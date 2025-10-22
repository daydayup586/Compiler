#pragma once

#include<vector>
#include<string>

#include"TopDefine.h"
#include"utilities.h"

using namespace std;

class MipsGenerator
{
public:
	MipsGenerator(const vector<string>& lexSymTab, SymbolTable* glbtab, const vector<Quaternion>& oriQRes,
		int mQid, const string& scrFile)
	{
		lexSymTable = lexSymTab;
		globalTab = glbtab;
		curQList = oriQRes;
		scrFName = scrFile;
		mainQid = mQid;

	}
	~MipsGenerator()
	{}
public:
	string scrFName;
	int mainQid;
public:
	vector<string> lexSymTable; //指向词法分析器的符号表
	SymbolTable* globalTab;		//语义分析器的全局符号表

	vector<Quaternion> curQList; //预处理的四元式结果
	map<int, string> labelTable; //四元式下标与标签的映射

	vector<Block> blockList; //基本块列表

	bool preprocess();//划分基本块前预处理
	void divideBlock();//划分基本块【必须调用上一个函数才能调用】

	void genMipsCode();//生成mips代码


};