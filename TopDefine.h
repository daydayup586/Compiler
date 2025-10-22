#pragma once
#pragma once

#include<vector>
#include<string>
#include<iostream>
#include<fstream>
#include<map>
#include<unordered_map>

#define DEBUG 0
#define BULID 1


#define MEM_ALLOC_FAIL -1  //内存分配失败
#define FILE_OPEN_FAIL -2  //文件打开失败
#define LEX_ERROR -101  //词法分析错误
#define GRAM_ERROR -102  //语法分析错误
#define SEMA_ERROR -103  //语义分析错误

#define SYM_REDIFINE -300  //语义分析——符号重定义

#define START "program"     //开始符号
#define EPSILON "$"         //空串
#define EXT      "'"        //拓广文法加入的标记
#define END "#"             //结束符号
#define ERROR "error"       //错误
#define ACC "acc"       //错误

#define INT_WIDTH 4

using namespace std;

enum STag
{
    VAR,
    FUN,
    ARRAY
};

enum DType
{
    INT,
    VOID
};


/// @brief 词法单元
class Token
{
public:
    string type;//类型
    string val;//属性值
    int line;//所在行
    int symId;//符号表中的位置
    Token(const string& t = "", const string& v = "", int l = -1, int sid = -1) :
        type(t), val(v), line(l), symId(sid)
    {

    }
};

/// @brief 语法项  left -> [right1,right2,right3,...]
class GrammarItem {
public:
    string left;
    vector<string> right;
    bool operator==(GrammarItem& gItem) const {
        return this->left == gItem.left && this->right == gItem.right;
    }

};

/// @brief 语法树结点
class GramTreeNode
{
public:
    // Token token; // 词法单元数据  
    string tag;     // 产生式的左部标识
    string semaVal;     // 语义值(关键字名字或者int值)
    int QId;      //四元式的位置（用于回填）pos 
    // int nextQId;    // 下一条四元式的序号
    GramTreeNode* parent; // 父结点
    vector<GramTreeNode*> children; // 子结点
    // vector<int>TList; //真出口列表
    // vector<int>FList; //假出口列表
    int TExit; //真出口
    int FExit; //假出口
    vector<int>NList; //下一条语句的出口列表

    // int pId; // 父结点id(在vector中的下标)
    // int id; // 自己id(在vector中的下标)
public:
    /*相关的有效信息*/
    int symId;          // 符号表中的位置
    STag tagType;     //语义类型（函数、变量等）
    DType dataType;    //数据类型(int void等)
    int dataVal;     //值，数组：存储空间大小，函数：参数个数。。。
    string place;       //地址入口
    int width = 0;          //宽度
    vector<int> dimInfo; //维度信息（数组对应维度就是维度，函数的dim[0]存参数个数）
    vector<string> paraList; //参数列表,数组调用是为维度地址

public:
    GramTreeNode() { semaVal = ""; symId = -1; dataVal = -1; }
    ~GramTreeNode() {}

};

/// @brief 四元式
class Quaternion
{
public:
    string op; // 操作符
    string arg1; // 操作数1
    string arg2; // 操作数2
    string res; // 结果
public:
    Quaternion(const string& o = "", const string& a1 = "", const string& a2 = "", const string& r = "") :
        op(o), arg1(a1), arg2(a2), res(r)
    {

    }

};

class SymbolTable;
/// @brief 符号表项
class SymbolTableItem
{
public:
    int sId; // 在符号表中的索引
    STag tagType;     //语义类型（函数、变量等）
    DType dataType;    //数据类型(int void等)
    int offset;         // 相对地址
    vector<int> dimList; // 维度(数组)
    SymbolTable* childTab = NULL;  // 指向子符号表的指针
};

class SymbolTable
{
public:
    SymbolTable() { addrWidth = 0; table = vector<SymbolTableItem>(); p = NULL; }
    ~SymbolTable() {}
public:
    int addrWidth;
    vector<SymbolTableItem> table;
    SymbolTable* p;
public:
    void reset();
    void addSymbol(SymbolTableItem item);

    void addNoDim(int sId, STag tType, DType dType, int offset);
    void addDim(int sId, vector<int>dm);
    void addFunTable(int sId, SymbolTable* funTable);



};

//代码块
class Block {
public:
    int begin;                  //入口
    int end;                    //出口
    vector<string> waitVar;     //待用变量
    vector<string> activeVar;   //活跃变量
    vector<string> uselessVar;   //无用变量
};
/* class GrammarTree
{
public:
    vector<GramTreeNode*> nodeList;
    int rootNode = -1;				//根结点指针
}; */



