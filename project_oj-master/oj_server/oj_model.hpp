#pragma once

#include "../comm/log.hpp"
#include "../comm/util.hpp"

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include<cassert>

namespace ns_model
{
    using namespace ns_log;
    using namespace ns_util;

    // 题目描述结构体
    struct Question
    {
        string number; // 题目编号
        string title;  // 题目的标题
        string star;   // 题目的难度
        int cpu_limit; // 题目的时间要求(S)
        int mem_limit; // 题目的空间要求(KB)
        string desc;   // 题目的描述
        string header; // 题目预设给用户在线编辑的代码
        string tail;   // 题目后台要判题的测试代码，这个后续要和header拼接一起交给判题函数
    };

    const string question_list = "./questions/questions.list";
    const string question_path = "./questions/";

    class Model
    {
    private:
        unordered_map<string, Question> questions; // 用来存储全部题目信息
    public:
        Model()
        {
            assert(LoadQuestionList());
        }
        ~Model(){}
        bool LoadQuestionList()
        {
            // 1.加载配置文件question_list中的题目列表信息
            ifstream in(question_list);
            if (!in.is_open())
            {
                LOG(FATAL) << "加载题库失败\n";
                return false;
            }

            // 2.开始读取题目列表信息:行读取
            string line;
            while (getline(in, line))
            {
                Question q;            // 存放单个题目信息
                vector<string> tokens; // 用来存放line读取并进行分割后得到的单个题目信息
                // 将line读到的题目信息，字符串分割到tokens中
                StringUtil::SplitString(line, &tokens, " ");

                if(tokens.size()!=5)
                {
                    LOG(WARNING)<<"加载部分题目信息失败\n";
                    continue;
                }

                q.number = tokens[0];
                q.title = tokens[1];
                q.star = tokens[2];
                q.cpu_limit = atoi(tokens[3].c_str());
                q.mem_limit = atoi(tokens[4].c_str());
                //DebugQuestion(q);
                // 3.从desc、header、tail文件中读取
                FileUtil::ReadFile(question_path + q.number + "/desc.txt", &(q.desc), true);
                FileUtil::ReadFile(question_path + q.number + "/header.cpp", &(q.header), true);
                FileUtil::ReadFile(question_path + q.number + "/tail.cpp", &(q.tail), true);

                // 4.将题目插入题目库中
                questions.insert(make_pair(q.number,q));
            }
            LOG(INFO)<<"加载题库成功啦！\n";
            in.close();
            return true;
        };

        bool GetAllQuestions(vector<Question>* out)
        {
            if(questions.size()==0)
            {
                LOG(ERROR)<<"用户来获取题库……但是题库为空\n";
                return false;
            }

            for(auto &q:questions)
            {
                out->push_back(q.second);
            }

            LOG(INFO)<<"用户获取题库成功！\n";
            return true;
        }

        bool GetOneQuetion(const string& number,Question* q)
        {
            auto it = questions.find(number);//从questions中根据题目编号查找相关题目

            if(it == questions.end()){
                LOG(ERROR)<<"用户查找题目编号："<<number<<" 失败\n";
                return false;
            }
            (*q) = it->second;
            LOG(INFO)<<"用户查找题目编号："<<number<<" 成功\n";
            return true;
        }

        void DebugQuestion(const struct Question& q)
        {
            cout<<q.number<<endl;
            cout<<q.title<<endl;
            cout<<q.star<<endl;
            cout<<q.cpu_limit<<endl;
            cout<<q.mem_limit<<endl;

        }
    };
}