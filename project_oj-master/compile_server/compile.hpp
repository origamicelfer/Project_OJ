#pragma once

#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>

#include "../comm/log.hpp"
#include "../comm/util.hpp"

using namespace std;

namespace ns_complier
{
    using namespace ns_log;
    using namespace ns_util;
    class Complier
    {
    public:
        Complier() {}
        ~Complier() {}

        static bool Compile(const string &file_name)
        {
            // 创建子进程
            pid_t pid = fork();
            if (pid < 0)
            {
                // 说明创建子进程失败
                LOG(ERROR) << "内部错误，创建子进程失败"
                           << "\n";
                return false;
            }
            else if (pid == 0)
            {
                // 子进程
                // 1.先打开stderr文件，为了后续编译时，将错误信息输出到stderr文件中
                umask(0);
                int _stderr = open(PathUtil::CompilerError(file_name).c_str(), O_CREAT | O_WRONLY, 0644);
                if (_stderr < 0)
                {
                    // 打开文件失败
                    LOG(WARNING) << "打开strerr文件失败"
                                 << "\n";
                    exit(1); //
                }

                // 到这里说明已经打开成功了，此时我们要将错误信息重定向到strerr文件中
                dup2(_stderr, 2);

                // 接下来正式开始使用程序替换，调用g++程序帮助编译
                // g++ -o target file_name -D COMPILER_ONLINE -std=c++11
                execlp("g++", "g++", "-o", PathUtil::Exe(file_name).c_str(),
                       PathUtil::Src(file_name).c_str(), "-D", "COMPILER_ONLINE", "-std=c++11", nullptr);

                // 程序替换后，当前域后续代码就不会再执行，但是我们也以防万一如果程序替换出错了
                LOG(ERROR) << "启动g++编译器失败"
                           << "\n";
                exit(1);
            }
            else
            {
                // 父进程
                waitpid(pid, nullptr, 0); // 等待子进程的结束
                // 进行到这一步，说明子进程已经成功完成了编译任务
                // 我们查看是否生成了相应的可执行程序
                if (FileUtil::IsFileExists(PathUtil::Exe(file_name)))
                {
                    LOG(INFO) << PathUtil::Src(file_name) << "编译成功！\n";
                    return true;
                }
                LOG(ERROR) << "编译失败，没有形成可执行程序"
                           << "\n";
                return false;
            }
        }
    };
}