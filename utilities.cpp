#include "utilities.h"
#include "TopDefine.h"


void printOneLexRes(fstream& fout, const Token& lexRes)
{
	fout << "type: " << lexRes.type << " val: " << lexRes.val << " line: " << lexRes.line << endl;
}

void printAllSemaRes(fstream& fout, const vector<Quaternion>& QRes)
{
	int i = 100;
	for (const auto& q : QRes)
	{
		//fout << i++ << "   ";
		//if (q.arg1.find('$') != -1&& q.res.find('$') != -1 )//去掉(:=, $ra, , [$sp])(+, $sp, 4, $sp)
		//	continue;
		fout << "(" << q.op << "," << q.arg1 << "," << q.arg2 << "," << q.res << ")" << endl;
	}

}

void printBlockRes(fstream& fout, const vector<Block> blkList, const vector<Quaternion>& newQRes)
{
	for (const auto& b : blkList)
	{
		for (int j = b.begin; j <= b.end; j++)
		{
			auto q = newQRes[j];
			fout << "(" << q.op << "," << q.arg1 << "," << q.arg2 << "," << q.res << ")" << endl;
		}
		fout << "wait var: ";
		for (const auto& wv : b.waitVar)
			fout << wv << " ";
		fout << endl;

		fout << "active var: ";
		for (const auto& av : b.activeVar)
			fout << av << " ";
		fout << endl;

		fout << "useless var: ";
		for (const auto& uv : b.uselessVar)
			fout << uv << " ";
		fout << endl;
		fout << endl;
	}

}



void SymbolTable::reset()
{
	addrWidth = 0;
	table.clear();
	p = NULL;
}

void SymbolTable::addSymbol(SymbolTableItem item)
{
	table.push_back(item);
}

void SymbolTable::addNoDim(int id, STag tType, DType dType, int offset)
{
	SymbolTableItem item;
	item.sId = id;
	item.tagType = tType;
	item.dataType = dType;
	item.offset = offset;

	//检查是否重复定义
	for (const auto& it : table)
	{
		if (it.sId == id)
		{
			cout << "Error: " << id << " has been defined." << endl;
			exit(SYM_REDIFINE);
		}
	}


	table.push_back(item);
}

void SymbolTable::addDim(int id, vector<int> dm)
{
	for (auto& it : table)
	{
		if (it.sId == id && (it.tagType == FUN || it.tagType == ARRAY)) //错！it.dataType == ARRAY
		{
			it.dimList = dm;
			return;
		}
	}
}

/// @brief 往函数的子符号表插入
/// @param id 
/// @param funTab 
void SymbolTable::addFunTable(int id, SymbolTable* funTab)
{
	for (auto& it : table)
	{
		if (it.sId == id && it.tagType == FUN)
		{
			it.childTab = funTab;
		}
	}
}

