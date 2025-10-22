#ifndef PARSERTREE_H
#define PARSERTREE_H

#include <QWidget>
#include<iostream>
#include"LexAnalyzer.h"
#include"Parser.h"
#include"parsertree.h"

namespace Ui {
    class ParserTree;
}

class ParserTree : public QWidget
{
    Q_OBJECT

public:
    explicit ParserTree(QWidget* parent = 0);
    QString GetFile(string filename);
    ~ParserTree();

private:
    Ui::ParserTree* ui;
};

#endif // PARSERTREE_H
