#pragma once

#include <iostream>
#include <string>
#include <sys/time.h>
#include <sys/stat.h>
#include <atomic>
#include <fstream>
#include <vector>
#include <boost/algorithm/string.hpp>

using namespace std;

namespace ns_util
{
    class TimeUtil
    {
    public:
        static string GetTimeStamp()
        {
            struct timeval time;
            gettimeofday(&time, nullptr);

            return to_string(time.tv_sec); // tv_sec代表的是秒
        }
        static string GetTimeMs()
        {
            struct timeval time;
            gettimeofday(&time, nullptr);

            return to_string(time.tv_sec * 1000) + to_string(time.tv_usec / 1000); // 生成毫秒时间戳
        }
    };
    const string temp = "./temp/";
    class PathUtil
    {
    public:
        static string AddSuffix(const string &file_name, const string &suffix)
        {
            string pathname = temp + file_name + suffix;
            return pathname;
        }
        // 编译时产生的临时文件
        static string Src(const string &file_name)
        {
            return AddSuffix(file_name, ".cpp");
        }
        static string Exe(const string &file_name)
        {
            return AddSuffix(file_name, ".exe");
        }
        static string CompilerError(const string &file_name)
        {
            return AddSuffix(file_name, ".compile_error");
        }

        // 运行时产生的临时文件
        static string Stdin(const string &file_name)
        {
            return AddSuffix(file_name, ".stdin");
        }
        static string Stdout(const string &file_name)
        {
            return AddSuffix(file_name, ".stdout");
        }
        static string Stderr(const string &file_name)
        {
            return AddSuffix(file_name, ".stderr");
        }
    };

    class FileUtil
    {
    public:
        static bool IsFileExists(const string &path_name)
        {
            struct stat st;
            if (stat(path_name.c_str(), &st) == 0)
            {
                // 说明存在
                return true;
            }

            return false;
        }

        static string UniqFileName()
        {
            atomic_uint id(0);
            id++;
            // 毫秒时间戳+原子性操作：保证唯一性！
            string t_ms = TimeUtil::GetTimeMs();
            string t_id = to_string(id);
            return t_ms + "_" + t_id;
        }

        static bool WriteFile(const string &target, const string &content)
        {
            ofstream out(target);
            // 看看文件是否有没有打开
            if (!out.is_open())
            {
                return false;
            }
            // 向target中写入content
            out.write(content.c_str(), content.size());
            // 关闭文件
            out.close();
            return true;
        }

        static bool ReadFile(const string &target, string *content, bool keep = false)
        {
            // 读之前先将content内容清除
            (*content).clear();

            ifstream in(target);
            if (!in.is_open())
            {
                return false;
            }

            string line;
            while (getline(in, line))
            {
                (*content) += line;
                (*content) += keep ? "\n" : ""; // keep决定是否要换行读取
            }
            in.close();
            return true;
        }
    };

    class StringUtil
    {
    public:
        // str: 输入型，目标要切分的字符串
        //  target: 输出型，保存切分完毕的结果
        //  sep: 指定的分割符
        void static SplitString(const string &str, vector<string> *target, const string &sep)
        {
            boost::split((*target), str, boost::is_any_of(sep), boost::algorithm::token_compress_on);
        }
    };
}