#include "Parser.h"
#include"utilities.h"
#include "widget.h"
#include "generate_asm.h"
#include "ui_widget.h"

#include"TopDefine.h"
#include"Parser.h"
#include"ObjCode.h"
#include "generate_asm.h"
#include<QMessageBox>

set<string> Parser::getStrFSet(const vector<string>& Ba)
{
    set<string> res;
    bool isAllEpsilon = true, isEnd = false;
    for (const auto& curN : Ba)
    {
        set<string> curNFIRST = FIRST[curN];
        if (!curNFIRST.erase(EPSILON))
        {
            isAllEpsilon = false; isEnd = true;
        }

        res.insert(curNFIRST.begin(), curNFIRST.end());

        if (isEnd)
            break;

    }

    if (isAllEpsilon)
        res.insert(EPSILON);
    return res;
}

int Parser::loadGrammar(const string& filename)
{
    fstream fp(filename, ios::binary | ios::in);
    if (!fp.is_open())
        return 0;
    bool once = true;
    while (1)
    {
        string str, tmp;
        int index;
        GrammarItem gItem;
        getline(fp, str);
        if (!fp.good())
            break;
        if (str == "\r")
            continue;
        str.erase(0, str.find_first_not_of(" "));
        str.erase(str.find_last_not_of(" ") + 1);
        index = str.find(" ");
        gItem.left = str.substr(0, index);
        if (gItem.left == START)
        {
            if (once)
            {
                gItem.right.clear();
                gItem.right.push_back(START);
                gItem.left = string(START) + EXT;
                grammarGenList.push_back(gItem);
                once = false;
                gItem.right.clear();
                gItem.left = START;
            }
        }
        index = str.find("->");
        str = str.substr(index + 3, str.length());
        while ((index = str.find(" ")) != -1)
        {
            gItem.right.push_back(str.substr(0, index));
            if (int(str.substr(0, index)[0]) == 0) {
                cout << str << endl;
                cout << "文法出错" << endl;
                exit(-201);
            }

            str = str.substr(index + 1, str.length());
        }
        index = str.find("\r");
        gItem.right.push_back(str.substr(0, index));
        if (int(str.substr(0, index)[0]) == 0) {
            cout << "文法出错" << endl;
            exit(-201);
        }
        grammarGenList.push_back(gItem);
        //cout << 'r' << endl;
    }
    return 1;
}

void Parser::getVTSet()
{
    for (auto it = grammarGenList.begin(); it != grammarGenList.end(); it++)
    {
        for (auto it1 = it->right.begin(); it1 != it->right.end(); ++it1)
            if (!VN.count(*it1))
                VT.insert(*it1);
    }
    VT.insert(END);
}

void Parser::getVNSet()
{
    for (auto it = grammarGenList.begin(); it != grammarGenList.end(); it++)
        VN.insert(it->left);
}

void Parser::buildGOTO()
{
    for (auto vn : VN)
    {
        for (int i = 0; i < LR1ProjCluster.size(); i++)
        {
            GOTO[{"I" + to_string(i), vn}] = GO[{"I" + to_string(i), vn}];
        }
    }
}

void Parser::buildACTION()
{
    for (int i = 0; i < LR1ProjCluster.size(); i++)
    {
        for (auto item : LR1ProjCluster[i])
        {
            //接受
            if (grammarGenList[item.index].left == string(START) + EXT && grammarGenList[item.index].right.front() == START && grammarGenList[item.index].right.size() == item.point)
            {
                ACTION[{"I" + to_string(i), END }] = ACC;
            }
            //移进
            else if (grammarGenList[item.index].right.size() > item.point)
            {
                string var = grammarGenList[item.index].right[item.point];
                if (VT.count(var))//是终结符
                {
                    string tmp = GO[{"I" + to_string(i), var}];
                    if (tmp != ERROR)
                        tmp = GO[{"I" + to_string(i), var}].substr(1, tmp.length());
                    ACTION[{"I" + to_string(i), var}] = string("s") + tmp;
                }
            }
            //规约
            else
            {
                for (auto fol : item.follow)
                {
                    ACTION[{"I" + to_string(i), fol}] = string("r") + to_string(item.index);
                }
            }
        }
    }
    //不能填表的全赋为error
    for (int i = 0; i < LR1ProjCluster.size(); i++)
    {
        for (auto vt : VT)
            if (ACTION[{"I" + to_string(i), vt }] == "")
                ACTION[{"I" + to_string(i), vt }] = ERROR;
    }
}

set<LR1Item> Parser::getCLOSURE(const set<LR1Item>& I)
{
    set< LR1Item > closure(I);			//project_set自身的所有项目都在闭包中
    set<LR1Item> old_project(I);	//辅助集合
    set<LR1Item> new_project;

    bool flag;
    while (true) {
        flag = false;
        for (const auto& i : old_project) {	//扫描上一次产生的所有项目
            if (grammarGenList[i.index].right.size() > i.point && VN.count((grammarGenList[i.index].right[i.point]))) {
                //A->α.Bβ型
                string vn = grammarGenList[i.index].right[i.point];

                //求出first(βa)
                set<string> firstba;

                //正确的求法！！！
                vector<string> Ba;
                for (int curP = i.point + 1; curP < grammarGenList[i.index].right.size(); curP++)
                {
                    Ba.push_back(grammarGenList[i.index].right[curP]);
                }
                firstba = getStrFSet(Ba);

                if (firstba.erase(EPSILON))
                {
                    for (const auto& follow : i.follow)
                        firstba.insert(follow);
                }



                for (int gp = 0; gp < grammarGenList.size(); gp++) {
                    //扫描所有B->γ型的产生式
                    if (grammarGenList[gp].left == vn) {
                        //若CLOSURE中不存在{B->γ,firstba},则加入
                        bool have = false;
                        for (auto it = closure.begin(); it != closure.end(); ++it) {
                            if (it->index == gp && it->point == 0) {
                                //项目在集合
                                have = true;
                                if (it->follow != firstba) {
                                    //若follows不完整,则插入新的follows
                                    flag = true;
                                    //由于集合元素的值无法修改,故只能覆盖之
                                    auto ngp = *it;
                                    for (auto firstba_elem : firstba)
                                        ngp.follow.insert(firstba_elem);
                                    closure.erase(it);
                                    closure.insert(ngp);
                                    new_project.insert(ngp);
                                }
                                break;
                            }
                        }
                        if (!have) {
                            //否则插入新项目
                            flag = true;
                            closure.insert({ gp,0,firstba });
                            new_project.insert({ gp,0,firstba });
                        }
                    }
                }
            }
        }
        if (!flag)	//不再增加,则返回
            break;
        old_project = new_project;	//对新添加项目进行下一轮扫描
        new_project.clear();
    }

    return closure;
}

map<string, set<LR1Item>> Parser::getProjectSet()
{
    set<string> tmp;
    map <string, set<LR1Item>> ProjectSet;
    tmp.insert(END);
    LR1Item init = { 0,0,tmp };
    set<LR1Item> _GO, J;
    vector <set<LR1Item> >C;
    set<set<LR1Item>> C_sup;
    J.insert(init);
    _GO = getCLOSURE(J);
    C.emplace_back(_GO);
    C_sup.insert(J);
    int num = 0;
    ProjectSet["I" + to_string(num++)] = C[0];

    for (int i = 0; i < C.size(); i++)
    {
        for (auto& vn : VN)//非终结符
        {
            J.clear();
            for (auto& elem : C[i])//遍历每一个项目
            {
                for (int j = 0; j < grammarGenList[elem.index].right.size(); j++)//找到项目中类似A->·vn的
                {
                    if (grammarGenList[elem.index].right[j] == vn && elem.point == j)//找到
                    {
                        J.insert({ elem.index,elem.point + 1,elem.follow });//点后移
                        break;
                    }

                }
            }
            _GO = getCLOSURE(J);    //获得GO（C[i],vn）
            if (_GO.size() > 0)    //不为空集
            {
                if (!C_sup.count(_GO))
                {
                    GO[{"I" + to_string(i), vn}] = "I" + to_string(num);
                    C.emplace_back(_GO);
                    C_sup.insert(_GO);
                    ProjectSet["I" + to_string(num++)] = _GO;
                }
                else
                {
                    vector<set<LR1Item>>::iterator it = find(C.begin(), C.end(), _GO);
                    vector<set<LR1Item>>::iterator begin = find(C.begin(), C.end(), C.front());
                    int index = it - begin;
                    GO[{"I" + to_string(i), vn}] = "I" + to_string(index);
                }
            }
            else
                GO[{"I" + to_string(i), vn}] = ERROR;
        }

        for (auto& vt : VT)
        {
            J.clear();
            for (auto& elem : C[i])
            {
                for (int j = 0; j < grammarGenList[elem.index].right.size(); j++)
                {
                    if (grammarGenList[elem.index].right[j] == vt && elem.point == j)
                    {
                        J.insert({ elem.index,elem.point + 1,elem.follow });
                        break;
                    }

                }
            }
            _GO = getCLOSURE(J);
            if (_GO.size() > 0)    //不为空集
            {
                if (!C_sup.count(_GO))
                {
                    GO[{"I" + to_string(i), vt}] = "I" + to_string(num);
                    C.emplace_back(_GO);
                    C_sup.insert(_GO);
                    ProjectSet["I" + to_string(num++)] = _GO;
                }
                else
                {
                    vector<set<LR1Item>>::iterator it = find(C.begin(), C.end(), _GO);
                    vector<set<LR1Item>>::iterator begin = find(C.begin(), C.end(), C.front());
                    int index = it - begin;
                    GO[{"I" + to_string(i), vt}] = "I" + to_string(index);
                }
            }
            else
                GO[{"I" + to_string(i), vt}] = ERROR;
        }
    }
    LR1ProjCluster = C;
    return ProjectSet;
}

Parser::Parser(const string& gramFile)
{
    if (!loadGrammar(gramFile))
    {
        cout << "fail to load grammar file: " + gramFile << endl;
        exit(-100);
    }
    getVNSet();  getVTSet();
    buildSingleFSet();
    getProjectSet();
    buildACTION();   buildGOTO();
}


void Parser::buildSingleFSet()
{
    for (auto it = VT.begin(); it != VT.end(); it++)//非终结符FIRST集为本身
    {
        FIRST[*it] = { *it };
    }

    vector<int> grammar_pointer;	//记录产生式右部第一个符号为非终结符的文法
    for (int i = 0; i < grammarGenList.size(); i++) {
        if (grammarGenList[i].right[0] == EPSILON)
            FIRST[grammarGenList[i].left].insert(EPSILON);
        else {
            auto first_elem = grammarGenList[i].right.front();
            if (VT.count(first_elem))
                FIRST[grammarGenList[i].left].insert(first_elem);
            else
                grammar_pointer.push_back(i);
        }
    }

    bool flag;
    while (1) {
        flag = false;
        for (const auto& i : grammar_pointer) {
            bool have_epsilon = false;
            for (const auto& elem_A : grammarGenList[i].right) {
                have_epsilon = false;
                if (VN.count(elem_A)) {
                    //考虑A->A..的特殊情况
                    if (grammarGenList[i].left == elem_A) {
                        if (FIRST[elem_A].count(EPSILON))
                            continue;
                        else
                            break;
                    }
                    //若出现A->B...,则将B的first集全部加到A中
                    for (const auto& elem_B : FIRST[elem_A]) {
                        if (elem_B == EPSILON) {
                            have_epsilon = true;
                            continue;	//epsilon不加入
                        }
                        int before = FIRST[grammarGenList[i].left].size();
                        FIRST[grammarGenList[i].left].insert(elem_B);
                        int after = FIRST[grammarGenList[i].left].size();
                        if (before < after)
                            flag = true;
                    }
                    if (!have_epsilon)
                        break;	//若不含空,则后续不用继续加入
                }
                else
                    break;
            }
            if (have_epsilon)	//如果产生式最后一个符号也含空,则将空加入First集
                FIRST[grammarGenList[i].left].insert(EPSILON);
        }
        if (!flag)	//如果first集不再增加,则返回
            break;
    }
}


int Parser::getSrcCodeByFile(const string& fname)
{
    ifstream file(fname, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        cout << "Failed to open file: " + fname << endl;
        return -1;
        exit(FILE_OPEN_FAIL);
    }

    streamsize size = file.tellg();
    file.seekg(0, ios::beg);

    stringstream ss;
    ss << file.rdbuf();

    lex.lexResFName = fname + ".lexRes";
    sema.semaResFName = fname + ".semaRes";
    lex.lexStr = ss.str();

    lex.idx = 0;
    lex.curLine = 0;
    lex.lexState = LEXSTART;
    lex.lexSymTable.clear();

    //sema.curCodeLine = 0;
    sema.mainEntryQId = -1;
    sema.tmpId = -1;
    sema.lexSymTable = NULL;
    //mode=BULID;
    sema.mode = DEBUG;
    sema.curCodeLine = 100;
    //sema.globalTable->reset();
    sema.interCodeList.clear();
    //sema.lexSymTable->clear();
    return 0;
}

string Parser::tryParse(int mode)
{
    fstream lexResOFile(lex.lexResFName, ios::out | ios::binary);
    if (!lexResOFile.is_open()) {
        cout << "Failed to open file: " + lex.lexResFName << endl;
        string fail; 
        fail = "Failed to open file:" + lex.lexResFName;
        return fail;
        exit(FILE_OPEN_FAIL);
    }


    string ParseResFName = "tryparse.txt";
    fstream ParseResOFile(ParseResFName, ios::out | ios::binary);
    if (!ParseResOFile.is_open()) {
        cout << "Failed to open file: " + ParseResFName << endl;
        string fail;
        fail = "Failed to open file:" + ParseResFName;
        return fail;
        exit(FILE_OPEN_FAIL);
    }



    fstream semaResOFile(sema.semaResFName, ios::out | ios::binary);
    if (!semaResOFile.is_open()) {
        cout << "Failed to open file: " + sema.semaResFName << endl;
        string fail;
        fail = "Failed to open file:" + sema.semaResFName;
        return fail;
        exit(FILE_OPEN_FAIL);
    }

    //打开词法结果文件
    if (mode == DEBUG)
    {


    }
    //S.lexRes_origin = Lexer_res;//词法单元检索
    //reverse(Lexer_res.begin(), Lexer_res.end());

    //vector<Symbol> tmp;
    //S.FuncVarList.push_back({ "global",tmp });//先把全局符号表加入

    //vector<string> State_S;//文法符号栈
    //vector<string> str_S;//读入的字符栈

    //vector<int> TN_S;//树结点的字符栈

    // return "Accept!!!";

    //string State = "", state_front, str_front, action, go;
    curLine = 0;

    vector<GramTreeNode*> STN_Stack; //语法树结点栈
    vector<string> State_Stack; //状态栈   
    State_Stack.push_back("I0");
    vector<string> Symbol_Stack; //符号栈
    Symbol_Stack.push_back(END);

    string action;              //动作
    string curState, curSym;  //当前状态,当前符号
    
    

    Token lexToken = lex.getLexToken();
    
    Token epsilon = Token(EPSILON, EPSILON, -1, -1);
    Token nextToken;

    if (mode == DEBUG)
        printOneLexRes(lexResOFile, lexToken);

    sema.lexSymTable = &(lex.lexSymTable); //语义分析器的符号表指针指向词法分析器的符号表

    //QMessageBox::information(this, "notice", "object code has been generated");
    if (lexToken.type == string(ERROR)) {
        string s = "lex_error in line";
        string line = to_string(lexToken.line);
        return s + line;
    }


    while (lex.lexState != LexState::LEXERR && lex.lexState != LexState::LEXEND)
    {

        if (lexToken.type == "EOL")  //读到行尾了，强制换行并再读
        {
            curLine++;
            lexToken = lex.getLexToken();
            if (lexToken.type == string(ERROR)) {
                string s = "lex_error in line";
                string line = to_string(lexToken.line);
                return s + line;
            }
            if (mode == DEBUG)
                printOneLexRes(lexResOFile, lexToken);
            continue;
        }
        //cout << "lex.state: " << lex.state << endl;
        curState = State_Stack.back();

        curSym = lexToken.type; //从词法分析器获取
        if (curSym == "OP")
            curSym = lexToken.val;
        if (curSym == "INT")
            curSym = "num_int";
        else if (curSym == "ID")
            curSym = "id";

        action = ACTION[{curState, curSym}];	//下一步act

        if (action[0] == 'r')  //规约
        {

            //debug
            //cout<<"规约"<<endl;
            //cout<<"action: "<<action<<"  curState: "<<curState<<endl;


            int gramIdx = atoi(action.substr(1, action.length()).c_str()); //规约的产生式下标
            int gramLen = grammarGenList[gramIdx].right.size(); //规约的产生式右部长度

            //构造语法树结点
            GramTreeNode* tn = new(nothrow) GramTreeNode();
            if (!tn)
            {
                cout << "内存分配失败" << endl;
                exit(MEM_ALLOC_FAIL);
            }

            tn->tag = grammarGenList[gramIdx].left;
            if (lexToken.type == "INT")
                tn->dataVal = atoi(lexToken.val.c_str());
            tn->semaVal = lexToken.val;
            tn->symId = lexToken.symId;
            //tn->
            // tn->id= grammarTree.nodeList.size();

            // 后续需要将状态栈和符号栈出栈gramLen个
            for (int i = 0; i < gramLen; i++)
            {
                //cout<<"pop: "<<State_Stack.back()<<" "<<Symbol_Stack.back()<<"   ";
                State_Stack.erase(State_Stack.end() - 1);
                Symbol_Stack.erase(Symbol_Stack.end() - 1);

                GramTreeNode* child = STN_Stack.back();
                tn->children.insert(tn->children.begin(), child);//这样插入的顺序是反的
                child->parent = tn;
                STN_Stack.erase(STN_Stack.end() - 1);

            }
            //cout<<endl;

            /* TODO:控制语句层次？ */


            /* TODO:END */





            /*调用语义分析子程序*/



            sema.semanticAnalyse(gramIdx, tn, grammarGenList[gramIdx]);//全部使用指针，不需要一个整体语法树了

            ParseResOFile << grammarGenList[gramIdx].left << "<--";
            for (int x = 0; x < grammarGenList[gramIdx].right.size(); x++) {
                ParseResOFile << grammarGenList[gramIdx].right[x] << ' ';
            }
            ParseResOFile << endl;

            /* 语义分析结束 */

            //存tn到语法树结点栈
            STN_Stack.push_back(tn);
            Symbol_Stack.push_back(tn->tag);
            curState = State_Stack.back();

            //goto
            string go = GOTO[{curState, tn->tag}];
            if (go == ERROR)
            {
                cout << "goto error" << endl;
                exit(-300);
            }
            State_Stack.push_back(go);


        }
        else if (action[0] == 's') //移进
        {
            GramTreeNode* tn = new(nothrow) GramTreeNode;
            if (!tn)
            {
                cout << "内存分配失败" << endl;
                exit(MEM_ALLOC_FAIL);
            }


            if (lexToken.type == "INT")
                tn->dataVal = atoi(lexToken.val.c_str());
            tn->semaVal = lexToken.val;
            tn->symId = lexToken.symId;

            STN_Stack.push_back(tn);  //语法树结点栈构造

            State_Stack.push_back("I" + action.substr(1, action.length())); //状态栈
            Symbol_Stack.push_back(curSym); //符号栈

            /*TODO:错误处理与恐慌模式*/

            /*TODO: END*/
            if (lex.isEPSToken(lexToken))//空串
                lexToken = nextToken;
            else {
                lexToken = lex.getLexToken();
                if (lexToken.type == string(ERROR)) {
                    string s = "lex_error in line";
                    string line = to_string(lexToken.line);
                    return s + line;
                }
            }

            if (mode == DEBUG)
                printOneLexRes(lexResOFile, lexToken);



        }
        else if (action == ACC) //接受
        {
            cout << "Accept!!!" << endl;
            /*TODO: 打印四元式*/


            if (mode == DEBUG)
                printAllSemaRes(semaResOFile, sema.interCodeList);
            /*TODO: END*/

            string corr = "correct";
            return corr;
        }
        else    //出错
        {
            //不能确定是不是出错，可能是空串
            if (lex.isEPSToken(lexToken))//插了空串都还错就是真错了
            {
                cout << "语法分析出错" << endl;
                //exit(GRAM_ERROR);
                /*TODO: 出错处理*/
                string grammer_err="PARSER_ERROR";
                return grammer_err;
                /*TODO: END*/
            }
            //else
            nextToken = lexToken;
            lexToken = epsilon;


            /* cout<<"语法分析出错"<<endl;
            exit(GRAM_ERROR); */
        }



    }

    if (lexResOFile.is_open()) {
        lexResOFile.close();
    }
    if (ParseResOFile.is_open()) {
        ParseResOFile.close();
    }
    string corr = "correct";
    return corr;
}