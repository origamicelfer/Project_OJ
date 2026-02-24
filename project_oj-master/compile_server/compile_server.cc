#include "compile_run.hpp"
#include "../comm/httplib.h"

using namespace ns_compile_run;
using namespace httplib;

void Usage(std::string proc)
{
    std::cerr << "Usage: "
              << "\n\t" << proc << " port" << std::endl;
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        Usage(argv[0]);
        return 1;
    }

    Server svr;

    //执行POST网络方法：用于向指定资源提交数据进行处理请求
    //这里Post的第一个参数随便怎么填，意思意思,只是给客户端用来指定的资源路径；第二个参数就是数据处理方法了，这里我们直接用lambda表达式
    svr.Post("/compile_run",[](const Request& req, Response& resp){
        string in_json = req.body;
        string out_json;
        if(!in_json.empty()){
            CompileAndRun::Start(in_json,&out_json);
            resp.set_content(out_json,"application/;charset=utf-8");
        }
    });

    svr.listen("0.0.0.0",atoi(argv[1]));//启动http服务
    return 0;
}