#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include<iostream>
#include"LexAnalyzer.h"
#include"Parser.h"
#include"parsertree.h"

using namespace std;

namespace Ui {
    class Widget;
}

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget* parent = 0);
    ~Widget();
    QString GetFile(string filename);


private:
    bool parser_sucess = true;
    Ui::Widget* ui;


public slots:
    void on_pb1_clicked();
    void on_pb2_clicked();
    void on_pb3_clicked();
};

#endif // WIDGET_H
