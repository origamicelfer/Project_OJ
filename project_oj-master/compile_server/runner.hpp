#pragma once

#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/resource.h>

#include "../comm/log.hpp"
#include "../comm/util.hpp"

using namespace std;

namespace ns_runner
{
    using namespace ns_log;
    using namespace ns_util;

    class Runner
    {
    public:
         Runner() {}
        ~Runner() {}
        static void SetProcLimit(int cpu_limit, int mem_limit)
        {
            // 设置CPU时长
            struct rlimit _cpu;
            _cpu.rlim_cur = cpu_limit;
            _cpu.rlim_max = RLIM_INFINITY;
            setrlimit(RLIMIT_CPU, &_cpu);

            // 设置空间内存大小
            struct rlimit _mem;
            _mem.rlim_cur = mem_limit * 1024; // 转化为KB
            _mem.rlim_max = RLIM_INFINITY;
            setrlimit(RLIMIT_AS, &_mem);
        }

        static int Run(const std::string &file_name, int cpu_limit, int mem_limit)
        {
            // 1.字符串接收3标准文件和需要执行程序的文件路径
            string exe_path = PathUtil::Exe(file_name);
            string _stdin = PathUtil::Stdin(file_name);
            string _stdout = PathUtil::Stdout(file_name);
            string _stderr = PathUtil::Stderr(file_name);

            // 2.打开3标准文件
            umask(0);

            int _stdin_fd = open(_stdin.c_str(), O_CREAT | O_WRONLY, 0644);
            int _stdout_fd = open(_stdout.c_str(), O_CREAT | O_WRONLY, 0664);
            int _stderr_fd = open(_stderr.c_str(), O_CREAT | O_WRONLY, 0664);

            if (_stdin_fd < 0 || _stdout_fd < 0 || _stderr_fd < 0)
            {
                LOG(ERROR) << "打开标准文件失败\n";
                return -1;
            }

            // 3.创建子进程，进行程序替换执行可执行程序
            pid_t pid = fork();
            if (pid < 0)
            {
                LOG(ERROR) << "创建子进程失败\n";
                // 先关闭文件描述符
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                return -2;
            }
            else if (pid == 0)
            {
                // 子进程
                // 先将标准输入、输出、错误(0,1,2)全部重定向到刚刚打开的文件描述符中
                dup2(_stdin_fd, 0);
                dup2(_stdout_fd, 1);
                dup2(_stderr_fd, 2);

                // 程序替换——执行可执行程序！
                execl(exe_path.c_str(), exe_path.c_str(), nullptr);

                exit(1);
            }
            else
            {
                int status = 0;
                waitpid(pid, &status, 0);
                close(_stdin_fd);
                close(_stdout_fd);
                close(_stderr_fd);
                // 运行到这，说明程序已经执行完了
                LOG(INFO) << "运行完毕, info: " << (status & 0x7F) << "\n";

                return (status & 0x7F);
            }
        }
    };
}