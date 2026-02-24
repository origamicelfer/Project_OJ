#pragma once

#include "../comm/log.hpp"
#include "../comm/util.hpp"
#include "runner.hpp"
#include "compile.hpp"

#include <unistd.h>
#include <signal.h>
#include <jsoncpp/json/json.h>

namespace ns_compile_run
{
    using namespace ns_log;
    using namespace ns_util;
    using namespace ns_runner;
    using namespace ns_complier;

    class CompileAndRun
    {
    public:
        static void RemoveTempFile(const string& file_name)
        {
             //清理文件的个数是不确定的，但是有哪些我们是知道的
            std::string _src = PathUtil::Src(file_name);
            if(FileUtil::IsFileExists(_src)) unlink(_src.c_str());

            std::string _compiler_error = PathUtil::CompilerError(file_name);
            if(FileUtil::IsFileExists(_compiler_error)) unlink(_compiler_error.c_str());

            std::string _execute = PathUtil::Exe(file_name);
            if(FileUtil::IsFileExists(_execute)) unlink(_execute.c_str());

            std::string _stdin = PathUtil::Stdin(file_name);
            if(FileUtil::IsFileExists(_stdin)) unlink(_stdin.c_str());

            std::string _stdout = PathUtil::Stdout(file_name);
            if(FileUtil::IsFileExists(_stdout)) unlink(_stdout.c_str());

            std::string _stderr = PathUtil::Stderr(file_name);
            if(FileUtil::IsFileExists(_stderr)) unlink(_stderr.c_str());
        }
        static string CodeToDesc(int code,const string& file_name)
        {
            string desc;
            switch (code)
            {
            case 0:
                desc = "编译运行成功";
                break;
            case -1 :
                desc = "提交的代码为空";
                break;
            case -2:
                FileUtil::ReadFile(PathUtil::CompilerError(file_name),&desc);
                break;
            case SIGABRT://6
                desc = "内存超过范围";
                break;
            case SIGXCPU ://24
                desc = "CPU使用超时";
                break;
            case SIGFPE://8
                desc = "浮点数溢出";
                break;
            default:
                desc = "未知："+ to_string(code);
                break;
            }

            return desc;
        }
        static void Start(const string &in_json, string *out_json)
        {
            // 1.将in_json转化为JSON对象
            Json::Value in_value;
            Json::Reader reader;
            reader.parse(in_json, in_value);

            // 2.获取in_json中的key值
            //   * 参数：
            //   * in_json: {"code": "#include...", "input": "","cpu_limit":1, "mem_limit":10240}
            
            string code = in_value["code"].asString();
            string input = in_value["input"].asString();
            int cpu_limit = in_value["cpu_limit"].asInt();
            int mem_limit = in_value["mem_limit"].asInt();

            // status_code > 0 : 进程收到了信号导致异常奔溃
            // status_code < 0 : 整个过程非运行报错(-1代码为空，-2编译报错未知错误等)
            // status_code = 0 : 整个过程全部完成
            int status_code = 0; // 记录编译和运行的最终结果
            int run_result = 0;  // 记录运行的结果
            Json::Value out_value;
            string file_name;//这个在上面得先声明，那不然后面goto END会报错
            if(code.size() == 0)
            {
                // 如果代码的数量为0，也就没有进行编译和运行的必要了
                status_code = -1;
                goto END;
            }
            
            // 3.生成.cpp文件
            file_name = FileUtil::UniqFileName(); // 生成独一无二的文件名
            if (!FileUtil::WriteFile(PathUtil::Src(file_name), code))
            {
                // 如果形成.cpp文件失败
                status_code = -2;
                goto END;
            }

            // 4.将.cpp文件进行编译
            if (!Complier::Compile(file_name))
            {
                // 如果编译失败
                status_code = -2;
                goto END;
            }

            // 5.编译没问题的话，开始运行可执行程序
            run_result = Runner::Run(file_name, cpu_limit, mem_limit);
            if (run_result < 0)
            {
                status_code = -2; // 未知错误
            }
            else if (run_result > 0)
            {
                // 程序运行崩溃了
                status_code = run_result;
            }
            else
            {
                // 运行成功
                status_code = 0;
            }

            END:
            //运行到这里，无论编译和运行结果如何，我们都要将结果填充进out_value当中
            //6.填充out_value
            //  out_json: {"status":"0", "reason":"","stdout":"","stderr":"",}
            out_value["status"] = status_code;
            out_value["reason"] = CodeToDesc(status_code,file_name);

            if(status_code==0)
            {
                //7.编译和运行都成功，就将运行完后的stdout和stderr填充进out_value
                string _stdout;
                FileUtil::ReadFile(PathUtil::Stdout(file_name),&_stdout,true);
                out_value["stdout"] = _stdout;

                string _stderr;
                FileUtil::ReadFile(PathUtil::Stderr(file_name),&_stderr,true);
                out_value["stderr"] = _stderr;
            }

            //8.将out_value转换为JSON格式的字符串
            Json::StyledWriter writer;
            *out_json = writer.write(out_value);

            //9.最后将所有临时文件清除
            RemoveTempFile(file_name);
        }
    };
}
