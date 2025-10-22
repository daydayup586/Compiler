#pragma once

#include<string>
#include<vector>
#include<set>
#include<map>
#include<iostream>
#include<fstream>
#include<unordered_map>
#include"TopDefine.h"


using namespace std;

class SemanticAnalyzer
{
public:
	SemanticAnalyzer();
	~SemanticAnalyzer();
public:
	vector<Quaternion> interCodeList; // 生成的中间代码
	// unordered_map<string, int> * lexSymTable; // 符号表
	vector<string>* lexSymTable; // 符号表

	SymbolTable* globalTable;          // 全局符号表
	//SymbolTable* curSymTable; // 当前符号表

	int tmpId; // 临时变量计数
	vector<SymbolTable*> symTabStack; // 地址表栈
	vector<int> offStack; // 符号表栈

	int curCodeLine; // 中间代码行数
	int mainEntryQId; //main入口

	int mode; // 
	string semaResFName;

public:
	void semanticAnalyse(int index, GramTreeNode* tn, const GrammarItem& gram);
	SymbolTableItem* getItem_AllTab(int sid);
	string newTmpVar(int idx, const GrammarItem& gram); // 生成新的临时变量
	string getEntry(int sid); // 获取符号表入口
	void emitQ(const Quaternion& Q, int idx, const GrammarItem& gram);






};