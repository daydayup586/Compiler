#include "widget.h"
#include "generate_asm.h"
#include "ui_widget.h"

#include"TopDefine.h"
#include"Parser.h"
#include"ObjCode.h"
#include "generate_asm.h"
#include<fstream>
#include<sstream>
#include<QMessageBox>

Parser parser("grammar_new_eps.txt");
vector<int> block_of_end;
vector<Quaternary_in_asm> quaternary_2;
Widget::Widget(QWidget* parent) :
    QWidget(parent),
    ui(new Ui::Widget)
{
    ui->setupUi(this);
    ui->pb2->setVisible(false);
    ui->pb3->setVisible(false);
    this->setWindowTitle("SimpleCompiler");
    //ui->pb3->setText("查看目标代码");
    
    string infile = "ray.txt";
    ui->textEdit->setText(GetFile(infile));    //ui的元素有六个文字框，两个输入框，三个按钮，也就是之前设计的形式
}

Widget::~Widget()
{
    delete ui;
}

QString Widget::GetFile(string filename) {              //将文件中的内容读入到输入框1中
    fstream fp(filename, ios::binary | ios::in);
    if (!fp.is_open())
    {
        return QString::fromStdString("error," + filename + " not exit");
    }
    ostringstream tmp;
    tmp << fp.rdbuf();
    fp.close();
    return QString::fromStdString(tmp.str());

}

void Widget::on_pb1_clicked()       //点击第一个按钮开始规约
{

    ui->textBrowser->setText("");
    ui->textBrowser_6->setText("");



    string infile = "newtxt.txt";
    //Lexical lexical;              //拿到词法分析器
    fstream out(infile, ios::binary | ios::out);  //打开一个文件
    QString tmp = ui->textEdit->toPlainText();    //将输入框中的内容放入tmp变量
    out << tmp.toStdString();                     //将tmp变量存入打开的文件
    out.close();
    string receive;
    int r = 0;
    r = parser.getSrcCodeByFile(infile);
    if (r == -1) {
        QMessageBox::warning(this, "error", "Failed to open files");
        return;
    }


    receive = parser.tryParse(DEBUG);
    if (receive!="correct") {
        QMessageBox::warning(this, "error", QString::fromStdString(receive));
        return;
    }

    int mainQid = parser.sema.mainEntryQId;
    cout << mainQid << endl;

    //vector<Quaternion>oriQRes = parser.sema.interCodeList;

    /*for (int i = 0; i < parser.sema.interCodeList.size(); i++) {
        cout << parser.sema.interCodeList[i].op << ' ' << parser.sema.interCodeList[i].arg1 << ' ' << parser.sema.interCodeList[i].arg2 << ' ' << parser.sema.interCodeList[i].res << endl;
    }
    cout << "as follows:" << endl;*/

    MipsGenerator mipsObj(parser.lex.lexSymTable, parser.sema.globalTable, parser.sema.interCodeList,
        mainQid, infile);

    mipsObj.genMipsCode();

    //block_of_end.clear();

    for (int i = 0; i < mipsObj.blockList.size(); i++) {
        mipsObj.blockList[i].begin += 100;
        mipsObj.blockList[i].end += 100;
        block_of_end.push_back(mipsObj.blockList[i].end);
        cout << mipsObj.blockList[i].end << endl;
    }
    cout << "+++++++++" << endl;


    //lexical.LexAnalyze(infile);                   //对这个写好的文件进行词法分析

    //Parser parser("grammar.txt");                 //以grammar.txt的语法规则为基准，进行语法分析
    //parser.buildSingleFIRST();                  
    //map <string, set<LR1_Project>> projectset = parser.getProjectSet();//【这一步内部建立了项目表项，不能删！！！】
    //parser.buildACTION();
    //parser.buildGOTO();
    //string message;
    //fstream fp("parser.txt", ios::binary | ios::app);   //打开一个fp文件
    //message = parser.tryParse("", &lexical);       

    //if (message == "Accept!!!")
    //    parser_sucess = true;
    //else
    //    parser_sucess = false;
    //cout << message << endl;
    //fp << message << endl;                          //把规约过程放入fp文件中
    //parser.drawTree(parser.parseTree);

    Quaternary_in_asm test_Quaternary_in_asm;
    quaternary_2.clear();
    

    test_Quaternary_in_asm.index = 99;
    test_Quaternary_in_asm.arg1 = "_";
    test_Quaternary_in_asm.arg2 = "_";
    test_Quaternary_in_asm.operator_type = "j";
    test_Quaternary_in_asm.result = "main";
    quaternary_2.push_back(test_Quaternary_in_asm);


    for (int i = 0; i < mipsObj.curQList.size(); i++) {

        cout << mipsObj.curQList[i].op << ' ' << mipsObj.curQList[i].arg1 << ' ' << mipsObj.curQList[i].arg2 << ' ' << mipsObj.curQList[i].res << endl;
        if (mipsObj.curQList[i].op == "Fmain") {
            continue;
        }
        
        if (mipsObj.curQList[i].arg1 == "") {
            mipsObj.curQList[i].arg1 = "_";
        }
        if (mipsObj.curQList[i].arg2 == "") {
            mipsObj.curQList[i].arg2 = "_";
        }
        if (mipsObj.curQList[i].op == "") {
            mipsObj.curQList[i].op = "_";
        }
        if (mipsObj.curQList[i].res == "") {
            mipsObj.curQList[i].res = "_";
        }

        test_Quaternary_in_asm.index = i + 100;
        test_Quaternary_in_asm.arg1 = mipsObj.curQList[i].arg1;
        test_Quaternary_in_asm.arg2 = mipsObj.curQList[i].arg2;
        test_Quaternary_in_asm.operator_type = mipsObj.curQList[i].op;
        test_Quaternary_in_asm.result = mipsObj.curQList[i].res;
        quaternary_2.push_back(test_Quaternary_in_asm);
    }



    for (auto q : quaternary_2) {
        cout << q.index << ":   " << q.operator_type << "   " << q.arg1 << "   " << q.arg2 << "   " << q.result << "" << endl;
    }

    cout << "*************" << endl;





    
    





    ui->textEdit_2->setText(GetFile("tryparse.txt"));
    ui->textEdit_2->moveCursor(QTextCursor::End);  //将光标移动到末尾
    if (!parser_sucess)
        QMessageBox::information(this, "fail", "Spec failed, please check the syntax!");
    else
    {
        ui->textBrowser->setText(GetFile("newtxt.txt.lexRes"));  //文本框中显示词法分析的结果
        QMessageBox::information(this, "success", "The quaternion has been generated in the file");
        ui->pb2->setVisible(true);
        ui->pb3->setVisible(true);

        /*vector<Quaternary_in_asm> quaternary_2;
        Quaternary_in_asm test_Quaternary_in_asm;
        for (int i = 0; i < parser.S.QList.size(); i++) {
            test_Quaternary_in_asm.index = parser.S.QList[i].first;
            test_Quaternary_in_asm.arg1 = parser.S.QList[i].second.arg1;
            test_Quaternary_in_asm.arg2 = parser.S.QList[i].second.arg2;
            test_Quaternary_in_asm.operator_type = parser.S.QList[i].second.op;
            test_Quaternary_in_asm.result = parser.S.QList[i].second.result;
            quaternary_2.push_back(test_Quaternary_in_asm);
        }*/

        /*parser.S.QList;
        cout << "***************************************************" << endl;
        for (int j = 0; j < quaternary_2.size(); j++) {
            cout << quaternary_2[j].index << ' ' << quaternary_2[j].operator_type << ' ' << quaternary_2[j].arg1 << ' ' << quaternary_2[j].arg2 << ' ' << quaternary_2[j].result << endl;
        }
        cout << "***************************************************" << endl;*/
        //Generate_asm generate_asm("mips.asm", quaternary_2);
        //int use_corrext = generate_asm.parse();

        //if (use_corrext == -1) {
        //    //使用了未赋值的变量
        //}

    }

}
void Widget::on_pb2_clicked()         //当点击第二个按钮时
{

    ui->textBrowser_6->setText(GetFile("newtxt.txt.semaRes"));      //在文本框中显示Quaternion.txt文件的内容，即生成的中间代码
}
void Widget::on_pb3_clicked()          //当点击第三个按钮时，将“tree.txt”文件中存储的树形结构信息转成图片显示在窗口中
{
    
    Generate_asm generate_asm("mips.asm", quaternary_2);
    int use_corrext = generate_asm.parse(block_of_end);
    if (use_corrext==-1) {
        QMessageBox::warning(this, "error", "Can't use unassigned variable");
        return;
    }
    else if (use_corrext == -2) {
        QMessageBox::warning(this, "error", "Array error");
        return;
    }

    QMessageBox::information(this, "notice", "object code has been generated");
    ParserTree* tree = new ParserTree;
    tree->show();//展示窗口
    

}
