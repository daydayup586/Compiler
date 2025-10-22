#include "SemaAnalyzer.h"

SemanticAnalyzer::SemanticAnalyzer()
{
    mainEntryQId = -1;
    tmpId = -1;
    lexSymTable = NULL;
    //mode=BULID;
    mode = DEBUG;
    curCodeLine = 100;
}

SemanticAnalyzer::~SemanticAnalyzer()
{
}

void SemanticAnalyzer::semanticAnalyse(int index, GramTreeNode* tn, const GrammarItem& gram)
{
    //cout << index << endl;
    //规约到
    if (1 == index) //program -> Q statements 完成了
    {
        globalTable = symTabStack.back();
        symTabStack.pop_back();
        globalTable->addrWidth = offStack.back();
        offStack.pop_back();
    }

    /* 函数、数组、变量声明部分 */
    if (9 == index || 10 == index)
        //函数声明：fun_state -> void | int id Q ( form_params )
    {
        tn->tagType = FUN;
        tn->dataType = (index == 9) ? VOID : INT;
        tn->semaVal = tn->children[1]->semaVal;
        // tn->val = 1;
        // tn->width = -1;

        SymbolTable* symTab = symTabStack.back();
        symTabStack.pop_back();
        int tempOffset = offStack.back();
        offStack.pop_back();

        symTabStack.back()->addNoDim(tn->children[1]->symId, tn->tagType, tn->dataType, tn->children[2]->QId);
        offStack.back() += 0;
        symTabStack.back()->addFunTable(tn->children[1]->symId, symTab);
        symTabStack.back()->addDim(tn->children[1]->symId, tn->children[4]->dimInfo);

        symTabStack.push_back(symTab);
        offStack.push_back(tempOffset);

        if (tn->semaVal == "main")
        {
            if (mainEntryQId != -1)
            {
                cout << "Error: main has been defined!" << endl;
                exit(SYM_REDIFINE);
            }
            else
            {
                mainEntryQId = interCodeList.size();
            }
        }

    }




    if (67 == index)
        //Q -> $
    {
        tn->QId = interCodeList.size();

        SymbolTable* tab = new(nothrow)SymbolTable;
        if (!symTabStack.empty())
            tab->p = symTabStack.back();

        //curSymTable = tab;
        symTabStack.push_back(tab);
        offStack.push_back(0); //当前符号表的偏移量


    }

    if (4 == index || 5 == index)
        //全局整数与数组：statement -> int id ;  statement -> int id array ;
    {
        tn->dataType = INT;
        tn->tagType = (4 == index) ? VAR : (tn->children[2]->tagType);
        tn->dataVal = (4 == index) ? 1 : (tn->children[1]->dataVal);
        tn->width = INT_WIDTH * tn->dataVal;

        symTabStack.back()->addNoDim(tn->children[1]->symId, tn->tagType, tn->dataType, offStack.back());
        offStack.back() += tn->width;

        if (5 == index)//数组:加入维度信息
        {
            symTabStack.back()->addDim(tn->children[1]->symId, tn->children[2]->dimInfo);
        }

        //规约是维度是反过来添加的，所以要反过来
        reverse(tn->dimInfo.begin(), tn->dimInfo.end());

    }
    if (6 == index)
    {
        tn->dataType = tn->children[0]->dataType;
        tn->tagType = tn->children[0]->tagType;
        tn->dataVal = tn->children[0]->dataVal;

        tn->width = tn->children[0]->width;

        SymbolTable* tab = symTabStack.back();
        symTabStack.pop_back();
        tab->addrWidth = tab->table.empty() ? 0 : offStack.back() - tab->table[0].offset;
        offStack.pop_back();
    }


    if (7 == index || 8 == index)
        //n维数组->n-1维：array -> [ num_int ] | array -> [ num_int ] array
    {
        tn->tagType = ARRAY;
        int childDataVal = (7 == index) ? 1 : tn->children[3]->dataVal;
        tn->dataVal = childDataVal * tn->children[1]->dataVal;

        if (8 == index)
            tn->dimInfo = tn->children[3]->dimInfo;
        tn->dimInfo.push_back(tn->children[1]->dataVal);

    }


    if (11 == index) //top空参数：form_params -> void 
        tn->dimInfo.push_back(0); //维度信息中加入0

    if (12 == index) //top非空参数：form_params -> form_param_list
        tn->dimInfo = tn->children[0]->dimInfo; //传递维度信息

    if (13 == index || 14 == index) //int参数声明的规约：
    //form_param_list -> int id | form_param_list -> int id , form_param_list
    {
        tn->tagType = VAR;
        tn->dataType = INT;
        tn->dataVal = 1;
        tn->width = INT_WIDTH;

        if (13 == index)
            tn->dimInfo.push_back(1);
        else
        {   //只有dim[0]存函数参数
            tn->dimInfo = tn->children[3]->dimInfo;
            tn->dimInfo[0] += 1;
        }

        symTabStack.back()->addNoDim(tn->children[1]->symId, tn->tagType, tn->dataType, offStack.back());
        offStack.back() += tn->width; //偏移量增加

        emitQ(Quaternion("defparam", "_", "_", "V" + to_string((offStack.back() - INT_WIDTH) / INT_WIDTH)), index, gram);
    }

    if (25 == index)
        //局部int 变量的申明:sen_var_state -> int id
    {
        tn->dataType = INT;
        tn->tagType = VAR;
        tn->dataVal = 1;
        tn->width = INT_WIDTH;

        //这一步对临时变量而言是往符号表中保存了【一个块入口】时的偏移地址，
        //块结束时通过这时候offStack.back()的偏移量与table[0]入口量做差获得块的偏移量变化,告知压栈
        symTabStack.back()->addNoDim(tn->children[1]->symId, tn->tagType, tn->dataType, offStack.back());

        offStack.back() += tn->width;

        emitQ(Quaternion("+", "$sp", to_string(tn->width), "$sp"), index, gram);

    }

    if (26 == index)
        //局部数组的申明：sen_var_state -> int id array
    {
        tn->dataType = INT;
        tn->tagType = ARRAY;
        tn->dataVal = tn->children[2]->dataVal;
        tn->width = INT_WIDTH * tn->dataVal;
        tn->dimInfo = tn->children[2]->dimInfo;
        reverse(tn->dimInfo.begin(), tn->dimInfo.end());

        symTabStack.back()->addNoDim(tn->children[1]->symId, tn->tagType, tn->dataType, offStack.back());
        offStack.back() += tn->width;

        symTabStack.back()->addDim(tn->children[1]->symId, tn->children[2]->dimInfo);

        emitQ(Quaternion("+", "$sp", to_string(tn->width), "$sp"), index, gram);

    }


    /*赋值部分*/

    if (30 == index) //赋值语句：sen_assign -> id = expression
    {
        int symId = tn->children[0]->symId;
        string p = getEntry(symId);
        if (p == "_")
            throw string("ERROR: ") + (*lexSymTable)[symId] + string("  undefineded! \n");
        else
        {
            emitQ(Quaternion("=", tn->children[2]->place, "_", p), index, gram); //对id赋值
            //tn->place = newTmpVar(index,gram);
            //emitQ(Quaternion("=",tn->children[2]->place,"_",tn->place),index,gram);//对整个表达式（规约的根）赋值
        }
    }

    if (31 == index) //sen_assign -> array = expression
    {
        /*if(tn->children[0]->dimInfo.size()!=1)
        {
            throw string("ERROR: Array is missing index.\n");
        }*/

        int symId = tn->children[0]->symId;
        string p = getEntry(symId);
        if (p == "_")
            throw string("ERROR: ") + (*lexSymTable)[symId] + string("  undefineded! \n");
        else
        {
            p[0] = 'A';
            emitQ(Quaternion("[]=", tn->children[2]->place, tn->children[0]->place, p), index, gram); //对id赋值
            //tn->place = newTmpVar(index,gram);
            //emitQ(Quaternion("=",tn->children[2]->place,"_",tn->place),index,gram);//对整个表达式（规约的根）赋值
        }

    }


    /* 各类控制语句*/
    if (23 == index || 24 == index)
        //sen_return -> return expression | sen_return -> return
    {
        //TODO: 这里有必要返回0吗string arg1 = (23==index)?tn->children[1]->place:"_";
        /*if(23==index)
           emitQ(Quaternion("=",tn->children[1]->place,"_","$v0"),index,gram);
         else
            emitQ(Quaternion("=","0","_","$v0"),index,gram); */

            //emitQ(Quaternion("return","_","_","_"),index,gram);


        string retAddr = (23 == index) ? tn->children[1]->place : "0";
        emitQ(Quaternion("return", retAddr, "_", "_"), index, gram);
    }

    if (27 == index)
        // 循环语句规约：sen_while -> while T ( ctrl_block ) M sentence_block
    {
        SymbolTable* tab = symTabStack.back();
        symTabStack.pop_back();
        tab->addrWidth = tab->table.empty() ? 0 : offStack.back() - tab->table[0].offset;
        offStack.pop_back();

        emitQ(Quaternion("-", "$sp", to_string(tab->addrWidth), "$sp"), index, gram);

        emitQ(Quaternion("j", "_", "_", to_string(tn->children[1]->QId)), index, gram);
        interCodeList[tn->children[3]->TExit].res = to_string(tn->children[5]->QId);
        interCodeList[tn->children[3]->FExit].res = to_string(interCodeList.size());

    }

    if (64 == index)
        // 循环控制：T -> 空
    {
        tn->QId = interCodeList.size(); //记录入口
    }


    if (28 == index)
        // if型条件判断：if ( ctrl_block ) M sentence_block
    {
        SymbolTable* tab = symTabStack.back();
        symTabStack.pop_back();
        tab->addrWidth = tab->table.empty() ? 0 : offStack.back() - tab->table[0].offset;
        offStack.pop_back();

        emitQ(Quaternion("-", "$sp", to_string(tab->addrWidth), "$sp"), index, gram);

        interCodeList[tn->children[2]->TExit].res = to_string(tn->children[4]->QId);
        interCodeList[tn->children[2]->FExit].res = to_string(interCodeList.size());
    }

    if (29 == index)
        //if-else型条件判断：if ( ctrl_block ) M sentence_block else N sentence_block
    {
        SymbolTable* tab = symTabStack.back();
        symTabStack.pop_back();
        tab->addrWidth = tab->table.empty() ? 0 : offStack.back() - tab->table[0].offset;
        offStack.pop_back();

        emitQ(Quaternion("-", "$sp", to_string(tab->addrWidth), "$sp"), index, gram);

        interCodeList[tn->children[2]->TExit].res = to_string(tn->children[4]->QId);
        interCodeList[tn->children[2]->FExit].res = to_string(tn->children[7]->QId);

        interCodeList[tn->children[7]->TExit].res = to_string(interCodeList.size());

    }

    if (32 == index)
        //真假出口控制块：ctrl_block -> expression
    {
        tn->TExit = interCodeList.size();
        emitQ(Quaternion("jnz", tn->children[0]->place, "_", "0"), index, gram);
        tn->FExit = interCodeList.size();
        emitQ(Quaternion("j", "_", "_", to_string(0)), index, gram);
    }

    if (65 == index)
        //真出口的规约
    {
        tn->QId = interCodeList.size(); //出口地址
        SymbolTable* tab = new(nothrow)SymbolTable;
        if (!tab)
            throw string("ERROR: create symbol table failed.\n");
        if (!symTabStack.empty())
            tab->p = symTabStack.back();

        //curSymTable = tab;
        symTabStack.push_back(tab);
        if (offStack.empty())
            offStack.push_back(0);
        else {
            int backOffset = offStack.back();
            offStack.push_back(backOffset);
        }
    }


    if (66 == index)
        //假出口的规约
    {
        SymbolTable* t = symTabStack.back();
        symTabStack.pop_back();
        t->addrWidth = t->table.empty() ? 0 : offStack.back() - t->table[0].offset;
        offStack.pop_back();

        emitQ(Quaternion("-", "$sp", to_string(t->addrWidth), "$sp"), index, gram);

        t = new(nothrow)SymbolTable;
        if (!t)
            throw string("ERROR: create symbol table failed.\n");
        if (!symTabStack.empty())
            t->p = symTabStack.back();
        //curSymTable = t;
        symTabStack.push_back(t);

        if (offStack.empty())
            offStack.push_back(0);
        else {
            int back_offset = offStack.back();
            offStack.push_back(back_offset);
        }

        tn->TExit = interCodeList.size();
        emitQ(Quaternion("j", "_", "_", to_string(0)), index, gram);
        tn->QId = interCodeList.size();
    }

    /* 表达式规约 */
    if (33 == index || 34 == index || 41 == index || 47 == index)
        //单运算符表达式规约到表达式：expression -> sin_op_expr
        //顶层项规约到单目表达式：sin_op_expr -> top_term
        //运算规约到top: top_term -> term 
         //因子规约到项: term -> factor
    {
        tn->place = tn->children[0]->place;
    }

    if (35 == index || 36 == index || 37 == index || 38 == index || 39 == index || 40 == index)
    {
        tn->place = newTmpVar(index, gram);

        string cmpOP = tn->children[1]->semaVal;
        emitQ(Quaternion("j" + cmpOP, tn->children[0]->place, tn->children[2]->place, to_string(interCodeList.size() + 3)), index, gram);

        emitQ(Quaternion("=", "0", "_", tn->place), index, gram);
        emitQ(Quaternion("j", "_", "_", to_string(interCodeList.size() + 2)), index, gram);
        emitQ(Quaternion("=", "1", "_", tn->place), index, gram);

    }


    if (42 == index || 43 == index || 44 == index || 45 == index || 46 == index ||
        48 == index || 49 == index) //运算符规约
       //低级运算规约到top_term: top_term -> term + top_term  | - & | ^
       //乘除运算规约到term: term -> factor * term | / 
    {
        tn->place = newTmpVar(index, gram);

        string cmpOP = tn->children[1]->semaVal;
        emitQ(Quaternion(cmpOP, tn->children[0]->place, tn->children[2]->place, tn->place), index, gram);

    }

    if (50 == index)
        //数值规约:factor -> num_int
    {
        tn->place = newTmpVar(index, gram);
        emitQ(Quaternion("=", tn->children[0]->semaVal, "_", tn->place), index, gram);
    }

    if (51 == index) //表达式规约:factor -> ( expression )
    {
        tn->place = tn->children[1]->place;
    }
    if (52 == index) //表达式规约:factor -> id
    {
        int symId = tn->children[0]->symId;
        string p = getEntry(symId);
        if (p == "_")
            throw string("ERROR: ") + (*lexSymTable)[symId] + string("  undefineded! \n");
        else
            tn->place = p;
    }
    if (53 == index) //数组索引规约：factor -> array
    {
        /*if(tn->children[0]->dimInfo.size()!=1)
            throw string("ERROR: Array is missing index.\n");*/

        int symId = tn->children[0]->symId;
        string p = getEntry(symId);
        if (p == "_")
            throw string("ERROR: ") + (*lexSymTable)[symId] + string("  undefineded! \n");
        else
        {
            p[0] = 'A';
            tn->place = newTmpVar(index, gram);
            emitQ(Quaternion("=[]", p, tn->children[0]->place, tn->place), index, gram);
        }
    }


    /* 过程调用 */

    if (54 == index) //过程调用规约：factor -> id call
    {
        int symId = tn->children[0]->symId;
        SymbolTableItem* item = getItem_AllTab(symId);

        if (!item)
            throw string("ERROR: ") + (*lexSymTable)[symId] + string(" is undefineded.\n");
        else if (item->dimList[0] != tn->children[1]->paraList.size())
            throw string("ERROR: ") + (*lexSymTable)[item->sId] + string(" is missing params.\n");

        emitQ(Quaternion("=", "$ra", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t0", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t1", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t2", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t3", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t4", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t5", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t6", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$t7", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$sp", "_", "$s0"), index, gram);
        emitQ(Quaternion("=", "$fp", "_", "[$sp]"), index, gram);
        emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "$s0", "_", "$fp"), index, gram);

        for (int i = tn->children[1]->paraList.size() - 1; i >= 0; i--) {
            emitQ(Quaternion("=", tn->children[1]->paraList[i], "_", "[$sp]"), index, gram);
            emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), index, gram);
        }

        // emitQ(Quaternion("jal", "_", "_", to_string(item->offset)),index,gram);
        emitQ(Quaternion("=", "$fp", "_", "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$fp"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t7"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t6"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t5"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t4"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t3"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t2"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t1"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$t0"), index, gram);
        emitQ(Quaternion("-", "$sp", to_string(4), "$sp"), index, gram);
        emitQ(Quaternion("=", "[$sp]", "_", "$ra"), index, gram);

        tn->place = newTmpVar(index, gram);
        emitQ(Quaternion("jal", to_string(item->offset), "_", tn->place), index, gram);
        //emitQ(Quaternion("=", "$v0", "_", tn->place),index,gram);
    }

    if (55 == index) //赋值语句规约: factor -> ( sen_assign ) 
    {
        tn->place = tn->children[1]->place;
    }

    if (56 == index || 57 == index) //过程调用规约：call -> ( call_params ) call -> ( )
    {
        tn->paraList = tn->children[1]->paraList;
    }

    if (58 == index) //过程调用参数规约到顶：actual_params -> actual_param_list
    {
        tn->paraList = tn->children[0]->paraList;
    }
    if (59 == index || 60 == index)
        //过程调用参数规约到顶：actual_param_list -> expression 
        //actual_param_list -> expression , actual_param_list
    {
        if (60 == index)
            tn->paraList = tn->children[2]->paraList;
        tn->paraList.push_back(tn->children[0]->place);
    }

    if (61 == index) //数组顶层规约：array -> id exp_array
    {
        int symId = tn->children[0]->symId;
        SymbolTableItem* item = getItem_AllTab(symId);
        if (!item)
            throw string("ERROR: ") + (*lexSymTable)[symId] + string(" undefineded! \n");

        //下边确认数组索引数量准确性

        tn->semaVal = tn->children[0]->semaVal;
        tn->symId = symId;
        tn->tagType = ARRAY;
        tn->dimInfo = item->dimList;
        tn->paraList = tn->children[1]->paraList;

        if (!(tn->dimInfo.size()) || item->tagType != ARRAY)
            throw string("ERROR: ") + (*lexSymTable)[symId] + (" isn't an array!");
        if (tn->dimInfo.size() != tn->paraList.size())
            throw string("ERROR: ") + (" illegal array dimension access!");
        /* if(1)//TODO:数组越界【这算是运行异常吧，编译器不管】
        {

        } */

        int curSize = 1;

        string p = getEntry(symId);
        string tmpPlace = newTmpVar(index, gram);
        emitQ(Quaternion("=", "0", "_", tmpPlace), index, gram);
        //for (int i = tn->dimInfo.size() - 1; i >= 0; i--)
        //////////////////////////////////////////////////////////////////
        reverse(tn->paraList.begin(), tn->paraList.end());
        for(int i =0;i<tn->dimInfo.size();i++)
        {
            string tmp = newTmpVar(index, gram);
            emitQ(Quaternion("=", to_string(curSize), "_", tmp), index, gram);
            string tmp2 = newTmpVar(index, gram);
            emitQ(Quaternion("*", tn->paraList[i], tmp, tmp2), index, gram);
            emitQ(Quaternion("+", tmp2, tmpPlace, tmpPlace), index, gram);

            curSize *= tn->dimInfo[i];

        }
        tn->place = tmpPlace;



        /* if  (tn->dimInfo.size() == 1)  //已经访问到值了
            tn->place = tn->children[1]->place; */

    }

    if (62 == index || 63 == index)
        //exp_array -> [ expression ]
        //exp_array -> [ expression ] exp_array
    {
        /* int symId = tn->children[3]->symId;
        tn->symId = symId; */
        tn->tagType = ARRAY;


        if (63 == index)
            tn->paraList = tn->children[3]->paraList;

        //在维度信息地址头部插入
        tn->paraList.insert(tn->paraList.begin(), tn->children[1]->place);



        //对数组而言，place就是偏移

    }


}

string SemanticAnalyzer::newTmpVar(int idx, const GrammarItem& gram)
{
    //更新地址表和符号表
    //获取栈顶符号表(当前符号表)
    SymbolTable* curSymTab = symTabStack.back();
    //更新地址表

    if (!curSymTab->table.size())
        curSymTab->addNoDim(-1, VAR, INT, offStack.back()); //临时变量在词法symbol表中的id是负数！！【用于压栈的临时变量可以不在符号表登记吧】
    offStack.back() += INT_WIDTH;


    //寄存器代码：
    emitQ(Quaternion("+", "$sp", to_string(4), "$sp"), idx, gram);//压栈    
    return "V" + to_string((offStack.back() - INT_WIDTH) / INT_WIDTH);

}

SymbolTableItem* SemanticAnalyzer::getItem_AllTab(int sid)
{
    SymbolTable* tp = symTabStack.back();
    while (tp) {
        //一级一级往上找

        //当前符号表
        for (int i = 0; i < tp->table.size(); i++) {
            if (tp->table[i].sId == sid) {
                return &(tp->table[i]);
            }
        }
        tp = tp->p;
    }
    return NULL;
}

string SemanticAnalyzer::getEntry(int sid)
{
    SymbolTable* tp = symTabStack.back();
    int offset;
    while (tp) {
        //一级一级往上找

        //当前符号表
        for (int i = 0; i < tp->table.size(); i++) {
            if (tp->table[i].sId == sid) {
                offset = tp->table[i].offset;

                //如果是变量或者数组，返回偏移量，否则返回空
                if (tp->table[i].tagType == VAR || tp->table[i].tagType == ARRAY) {
                    if (tp->p)
                        return string("V") + to_string(offset / INT_WIDTH); //局部变量
                    else
                        return string("G") + to_string(offset / INT_WIDTH); //全局变量
                }
            }
        }
        tp = tp->p;
    }
    return "_";
}

void SemanticAnalyzer::emitQ(const Quaternion& Q, int idx, const GrammarItem& gram)
{
    static int lastIdx = -1;

    //cout << curCodeLine << " ";
    cout << "(" << Q.op << ", ";
    cout << Q.arg1 << ", ";
    cout << Q.arg2 << ", ";
    cout << Q.res << ")";

    if (mode == DEBUG && lastIdx != idx)
    {
        cout << "    ";
        cout << gram.left << "->";
        for (int i = 0; i < gram.right.size(); i++)
            cout << gram.right[i] << " ";

    }
    lastIdx = idx;
    cout << endl;

    if (Q.arg1.find('$') != -1 && Q.res.find('$') != -1)
        return;
    interCodeList.push_back(Q);
    curCodeLine++;

}


