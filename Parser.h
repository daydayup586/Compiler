#pragma once
#include <string>
#include <vector>
#include <set>
#include <map>
#include <iostream>
#include <fstream>
#include <sstream>
#include"TopDefine.h"
#include"LexAnalyzer.h"
// #include"SymbolTable.h"
#include"SemaAnalyzer.h"

using namespace std;






/// @brief LR1项
class LR1Item {
public:
    int index;
    int point;// 0表示·在最前面，以此类推
    set<string> follow;

    bool operator<(const LR1Item& item) const {
        if (this->index < item.index)
            return true;
        else if (this->index > item.index)
            return false;
        else if (this->point < item.point)
            return true;
        else if (this->point > item.point)
            return false;
        else if (this->follow.size() < item.follow.size())
            return true;
        else if (this->follow.size() > item.follow.size())
            return false;
        else {
            for (auto it1 = this->follow.cbegin(), it2 = item.follow.cbegin();
                it1 != this->follow.cend();
                ++it1, ++it2) {
                if (*it1 < *it2)
                    return true;
                else if (*it1 > *it2)
                    return false;
            }
            return false;
        }
    }

    bool operator==(const LR1Item& item) const {
        //重载运算符，方便项目间比较
        return this->index == item.index && this->point == item.point && this->follow == item.follow;
    }
    bool operator!=(const LR1Item& item) const {
        //重载运算符，方便项目间比较
        return !(*this == item);
    }

};


/// @brief 错误记录
class ErrorItem {
public:
    int errorLine;
    string errorToken;
    ErrorItem(int errLine = -1, string errToken = "") {
        this->errorLine = errLine;
        this->errorToken = errToken;
    }
};

/// @brief 语法分析器
class Parser {
public:
    /* LR1需要的数据结构 */
    set<string> VT;//终结符
    set<string> VN;//非终结符
    map<string, set<string>> FIRST;//first集
    vector<GrammarItem> grammarGenList;//文法产生式
    vector<set<LR1Item>>  LR1ProjCluster; //项目集规范族
    map<pair<string, string>, string> GO;  //GO集合，例如GO(I0,a)=I2
    map<pair<string, string>, string> GOTO;
    map<pair<string, string>, string> ACTION;

    /* 语法分析需要的辅助数据结构 */
    // GrammarTree grammarTree;
    // string gramFile;
public:
    LexicalAnalyzer lex;
    SemanticAnalyzer sema;

public:
    set<string> getStrFSet(const vector<string>& Ba);         //求Ba（非单个符号）的first集
    void buildSingleFSet();                                   //求所有单个非终结符的first集

    int loadGrammar(const string& filename);
    void getVTSet();
    void getVNSet();

    void buildGOTO();
    void buildACTION();

    set<LR1Item> getCLOSURE(const set<LR1Item>& I);  //求项目集I的闭包
    map <string, set<LR1Item>> getProjectSet();  //求LR(1)文法的项目集表

    Parser(const string& gramFile);

    int  getSrcCodeByFile(const string& fname);  //从文件中读取源代码
    string tryParse(int mode = BULID);    //语法分析
public:
    /* 画图和debug之类的 */

public:
    int curLine = 0;  //语法分析器指针当前行数
    vector<ErrorItem> errorList;


};


