#include "ObjCode.h"


bool MipsGenerator::preprocess()
{
    int main_id = -1;
    int main_offset;


    for (int i = 0; i < lexSymTable.size(); i++) {
        if (lexSymTable[i] == "main")
        {
            main_id = i;
            break;
        }
    }


    for (int i = 0; i < globalTab->table.size(); i++) {
        if (globalTab->table[i].sId == main_id) {
            main_offset = globalTab->table[i].offset;
            break;
        }
    }

    //labelTable[main_offset] = "Fmain";
    int normal_label_count = 0;
    int function_label_count = 0;

    int flag = 0;
    for (int i = 0; i < curQList.size(); i++) {
        Quaternion* e = &curQList[i];

        if (e->op == "defparam" && flag == 0) {
            labelTable[i] = "F" + to_string(function_label_count++);
        }


        if (e->op == "defparam") {
            flag = 1;
        }
        else {
            flag = 0;
        }
        if (e->op == "jal") {
            if (labelTable.find(stoi(e->arg1)) == labelTable.end())
                labelTable[stoi(e->arg1)] = "F" + to_string(function_label_count++);
            e->arg1 = labelTable[stoi(e->arg1)];
        }
        else if (e->op[0] == 'j')
        {
            if (labelTable.find(stoi(e->res)) == labelTable.end())
                labelTable[stoi(e->res)] = "L" + to_string(normal_label_count++);
            e->res = labelTable[stoi(e->res)];
        }
    }

    vector<Quaternion> newcode;
    for (auto i = 0; i < curQList.size(); i++) {
        if (i == mainQid)
            newcode.push_back(Quaternion("main", "", "", ""));
        Quaternion e = curQList[i];
        if (labelTable.find(i) != labelTable.end()) {
            Quaternion label = { labelTable[i],"","","" };
            newcode.push_back(label);

        }
        newcode.push_back(e);
    }

    curQList = newcode;
    return true;
}

void MipsGenerator::divideBlock()
{
    Block block;
    for (auto i = 0; i < curQList.size(); i++) {
        Quaternion e = curQList[i];
        bool jmp_flag = (i - 1 >= 0 && (curQList[i - 1].op[0] == 'j' || curQList[i - 1].op == "return"));
        if (i == 0 || e.op[0] == 'L' || e.op[0] == 'F' || jmp_flag) {
            block.begin = i;
            block.waitVar.clear();
            block.activeVar.clear();
        }

        if ((e.res[0] == 'V' || e.res[0] == 'A') && find(block.waitVar.begin(), block.waitVar.end(), e.res) == block.waitVar.end())
            block.waitVar.push_back(e.res);
        if ((e.arg1[0] == 'V' || e.arg1[0] == 'A') && find(block.waitVar.begin(), block.waitVar.end(), e.arg1) == block.waitVar.end())
            block.waitVar.push_back(e.arg1);
        if ((e.arg2[0] == 'V' || e.arg2[0] == 'A') && find(block.waitVar.begin(), block.waitVar.end(), e.arg2) == block.waitVar.end())
            block.waitVar.push_back(e.arg2);
        if ((e.arg1[0] == 'V' || e.arg1[0] == 'A') && find(block.activeVar.begin(), block.activeVar.end(), e.arg1) == block.activeVar.end())
            block.activeVar.push_back(e.arg1);
        if ((e.arg2[0] == 'V' || e.arg2[0] == 'A') && find(block.activeVar.begin(), block.activeVar.end(), e.arg2) == block.activeVar.end())
            block.activeVar.push_back(e.arg2);

        bool enter_flag = ((i + 1 < curQList.size() && (curQList[i + 1].op[0] == 'L' || curQList[i + 1].op[0] == 'F')) || e.op[0] == 'j' || e.op == "return" || e.op == "break");
        if (enter_flag) {
            block.end = i;
            blockList.push_back(block);
        }
    }

    // 对于while语句要特判
    map<string, int> mapJ2ID;
    for (auto pos = 0; pos < curQList.size(); pos++) {
        if (curQList[pos].op[0] == 'L')
            mapJ2ID[curQList[pos].op] = pos;
    }

    for (auto i = 0; i < blockList.size(); i++) {
        Block* blk = &blockList[i];
        // 如果这个基本块是函数返回块，那么这个基本块内的赋值变量肯定不会之后的块所用到
        if (curQList[blk->end].op == "return") {
            blk->uselessVar = blk->waitVar;
            blk->waitVar.clear();
        }
        // 这个基本块不发生返回
        else {
            vector<string> realWaitVarList;
            // 对于while语句要特判
            int pos = blockList[i + 1].begin;
            int prepos = pos - 1;
            while (prepos < curQList.size()) {
                if (mapJ2ID.find(curQList[prepos].res) != mapJ2ID.end() && mapJ2ID[curQList[prepos].res] < pos) {
                    pos = mapJ2ID[curQList[prepos].res];
                    prepos = mapJ2ID[curQList[prepos].res];
                }
                prepos++;
            }

            while (pos < curQList.size() && curQList[pos].op[0] != 'F') //在到下一个函数之前找
            {
                if (find(blk->waitVar.begin(), blk->waitVar.end(), curQList[pos].arg1) != blk->waitVar.end() && find(realWaitVarList.begin(), realWaitVarList.end(), curQList[pos].arg1) == realWaitVarList.end())
                    realWaitVarList.push_back(curQList[pos].arg1);
                if (find(blk->waitVar.begin(), blk->waitVar.end(), curQList[pos].arg2) != blk->waitVar.end() && find(realWaitVarList.begin(), realWaitVarList.end(), curQList[pos].arg2) == realWaitVarList.end())
                    realWaitVarList.push_back(curQList[pos].arg2);
                pos++;
            }

            for (auto j = 0; j < blk->waitVar.size(); j++) {
                if (find(realWaitVarList.begin(), realWaitVarList.end(), blk->waitVar[j]) == realWaitVarList.end())
                    blk->uselessVar.push_back(blk->waitVar[j]);
            }
            blk->waitVar = realWaitVarList;
        }
    }
}

void MipsGenerator::genMipsCode()
{
    preprocess();
    divideBlock();

    //输出划分结果
    fstream blkResOFile(scrFName + ".blkRes", ios::out | ios::binary);
    if (!blkResOFile.is_open()) {
        cout << "Failed to open file: " + scrFName + ".blkRes" << endl;
        exit(FILE_OPEN_FAIL);
    }

    printBlockRes(blkResOFile, blockList, curQList);

}
