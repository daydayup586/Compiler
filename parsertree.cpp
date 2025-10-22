#include "parsertree.h"
#include "ui_parsertree.h"
#include<QProcess>
#include<QGraphicsScene>
#include<iostream>
#include"TopDefine.h"
#include<fstream>
#include<sstream>
using namespace std;


QString ParserTree::GetFile(string filename) {              //将文件中的内容读入到输入框1中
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



ParserTree::ParserTree(QWidget* parent) :
    QWidget(parent),
    ui(new Ui::ParserTree)
{
    ui->setupUi(this);
    //resize(1800, 1000);//设置窗口大小
    this->setWindowTitle("mips");
    //QString m = "bin/dot.exe";
    //QStringList arguments;
    //arguments << "tree.txt" << "-Tpng" << "-o" << "tree.png";//给dot.exe的指令
    //QProcess* pro = new QProcess;
    //pro->execute(m, arguments);//执行dot.exe
    //QPixmap image;
    //image.load("tree.png");
    //QGraphicsScene* scene = new QGraphicsScene();
    //scene->addPixmap(image);//将图片显示在窗口
    //ui->graphicsView->resize(1800, 980);
    //ui->graphicsView->setScene(scene);
    //ui->graphicsView->centerOn(0, 0);
    string infile = "mips.asm";
    ui->textBrowser->setText(GetFile(infile));;
}

ParserTree::~ParserTree()
{
    delete ui;
}
