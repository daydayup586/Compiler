#pragma once
#include<vector>
#include<string>
#include<iostream>
#include<fstream>

#include"TopDefine.h"
using namespace std;

void printOneLexRes(fstream& fout, const Token& lexRes);

void printAllSemaRes(fstream& fout, const vector<Quaternion>& QRes);

void printBlockRes(fstream& fout, const vector<Block> blkList, const vector<Quaternion>& newQRes);