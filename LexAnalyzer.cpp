#include "LexAnalyzer.h"
#include "TopDefine.h"
#include<QMessageBox>
LexicalAnalyzer::LexicalAnalyzer()
{
    idx = 0;
    curLine = 0;
    lexState = LEXSTART;
}

LexicalAnalyzer::~LexicalAnalyzer()
{
}


Token LexicalAnalyzer::getLexToken()
{
    string tmp;
    pair<string, pair<string, int>> save;
    int maxLen = lexStr.size();

    while (idx < maxLen)
    {
        char start, next;//当前的与下一个字符
        string op;      //操作符就将start和next拼接起来
        start = lexStr[idx];
        next = (idx + 1 < maxLen) ? lexStr[idx + 1] : '\0';
        op += start; op += next;


        switch (lexState)
        {
            case LEXSTART:
            {
                if (start == ' ' || start == '\t' || start == '\r') //空格、制表符、回车符
                {
                    lexState = LEXSTART;
                    idx++;

                }
                else if (start == '\n') //换行符
                {
                    lexState = LEXSTART;
                    curLine++;
                    idx++;
                    return Token("EOL", string("-1"), curLine, -1);

                }
                else if (start == '/' && next == '/')
                {
                    lexState = LINECOM;
                    idx += 2;

                }
                else if (start == '/' && next == '*')
                {
                    lexState = BLOCKCOM;
                    idx += 2;

                }
                else if (start == '+' || start == '-')
                {
                    lexState = OP;
                    //idx++;
                    //return Token(string(OP),string(1,start),curLine,string(OP));
                }
                else if (
                    start == '*' || start == '/' || start == '(' || start == ')' || start == '{' || start == '}' ||
                    start == ';' || start == ',' || start == '[' || start == ']' || start == '=' || start == '<' ||
                    start == '>' || start == '!' || start == '&' || start == '|' || start == '%' || start == '~' ||
                    start == '^' || start == '?')
                {
                    lexState = OP;
                    //idx++;  //后面还要进一步判断
                    // return Token(string(OP),string(1,start),curLine,string(OP));
                }

                else if (start >= '0' && start <= '9')
                {
                    tmp = "";
                    tmp += start; idx++;
                    lexState = NUM;

                }
                else if ((start >= 'a' && start <= 'z') || (start >= 'A' && start <= 'Z') || start == '_')
                {
                    tmp = "";
                    tmp += start; idx++;
                    lexState = SYMBOL;

                }
                else
                {
                    lexState = LEXERR;
                }
                break;
            }
            case OP:
            {
                //是双目运算符
                if (op == "&&" || op == "||" || op == "==" || op == "!=" || op == "<=" || op == ">=")
                {
                    idx += 2;
                    lexState = LEXSTART;
                    return Token("OP", op, curLine, -1);

                }
                //是单目运算符
                else //if
                {
                    idx++;
                    lexState = LEXSTART;
                    string sinOP = "";
                    sinOP += start;
                    return Token("OP", sinOP, curLine, -1);

                }
                break;
            }
            case NUM:
            {
                if (start >= '0' && start <= '9')
                {
                    tmp += start; idx++;
                    //lexState=NUM;

                }
                /* else if(start=='.')
                {
                    tmp+=start; idx++;
                    lexState=NUM;

                }
                else if(start=='e'||start=='E')
                {
                    tmp+=start; idx++;
                    lexState=NUM;

                }*/
                /* else if(start=='+'||start=='-')
                {
                    if(next>='0'&&next<='9')
                    {
                        tmp+=start; idx++;
                        lexState=NUM;
                    }
                    else
                    {
                        lexState=LEXERR;
                    }
                } */
                else
                {
                    lexState = LEXSTART;
                    return Token("INT", tmp, curLine, -1);
                }
                break;
            }
            case SYMBOL:
            {
                if ((start >= 'a' && start <= 'z') || (start >= 'A' && start <= 'Z') ||
                    (start == '_') || (start >= '0' && start <= '9'))
                {
                    tmp += start; idx++;
                    //lexState=SYMBOL;
                }
                else //符号结束了，要检测它到底是啥
                {
                    //是关键词
                    if (tmp == "int" || tmp == "void" || tmp == "if" || tmp == "else" ||
                        tmp == "while" || tmp == "break" || tmp == "continue" || tmp == "return")
                    {
                        lexState = LEXSTART;
                        return Token(tmp, tmp, curLine, -1);
                    }
                    else  //是ID
                    {
                        lexState = LEXSTART;
                        //迭代器
                        vector<string>::iterator it = find(lexSymTable.begin(), lexSymTable.end(), tmp);
                        if (it == lexSymTable.end())
                        {
                            lexSymTable.push_back(tmp);
                            return Token("ID", tmp, curLine, lexSymTable.size() - 1);
                        }
                        else
                        {
                            int index = std::distance(lexSymTable.begin(), it);
                            return Token("ID", tmp, curLine, index);
                            // lexSymTable[tmp]++;
                        }


                    }

                }
                break;
            }
            case BLOCKCOM:
            {
                if (start == '*' && next == '/')
                {
                    lexState = LEXSTART;
                    idx += 2;
                }
                else if (start == '\n')
                {
                    curLine++;  idx++;
                    return Token("EOL", string("-1"), curLine, -1);
                }
                else
                {
                    //状态不变
                    idx++;
                }
                break;
            }
            case LINECOM:
            {
                if (start == '\n')
                {
                    lexState = LEXSTART;
                    curLine++; idx++;

                    return Token("EOL", string("-1"), curLine, -1);
                }
                else
                {
                    //状态不变
                    idx++;
                }
                break;
            }
            case LEXERR:
            {
                lexState = LEXERR;
                cout << "Lexical Error: " << start << " at line " << curLine << endl;
                
                //exit(LEX_ERROR);
                return Token(string(ERROR), string("-1"), curLine, -1);
                break;
            }
            default:
                break;

        }

    }
    return Token(string(END), string("-1"), curLine, -1);
}

bool LexicalAnalyzer::isEPSToken(const Token& t)
{
    if (t.type == string(EPSILON) && t.val == string(EPSILON))
        return true;
    return false;
}
