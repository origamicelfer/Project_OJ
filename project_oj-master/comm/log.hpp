#pragma once

#include<iostream>
#include<string>
#include"util.hpp"

using namespace std;

namespace ns_log
{
    using namespace ns_util;
    //日志等级
    enum
    {
        INFO,
        DEBUG,
        WARNING,
        ERROR,
        FATAL
    };

    inline ostream& Log(const string& level,const string&file_name,int line)
    {
        string message;
        //1.添加日志等级
        message += "[" + level + "]";

        //2.添加文件名
        message += "[" + file_name + "]";

        //3.添加报错行
        message += "[" + to_string(line) + "]";

        //4.添加时间信息
        string ts = TimeUtil::GetTimeStamp();
        message += "[" + ts + "]" ;

        // cout 本质 内部是包含缓冲区的,将message内容存储进缓冲区
        cout<<message;//不要endl刷新

        return cout;
    }

     // LOG(INFo) << "message" << "\n";
    // 开放式日志
    #define LOG(level) Log(#level, __FILE__, __LINE__)
    //#level加上#是将整数转换为字符串，__FILE__,__LINE__分别表示当前文件名和报错行
}
