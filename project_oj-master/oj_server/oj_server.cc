#include <iostream>
#include <signal.h>

#include "../comm/httplib.h"
#include "oj_control.hpp"

using namespace httplib;
using namespace ns_control;

static Control *ctrl_ptr = nullptr;

void Recovery(int signo)
{
    ctrl_ptr->RecoveryMachine();
}

int main()
{

    //退出oj_server时，重新打开所有主机
    signal(SIGQUIT, Recovery);
    //用户请求的服务路由功能
    Server svr;

    Control ctrl;
    ctrl_ptr = &ctrl;

    //1.获取所有的题目列表,渲染成网页
    svr.Get("/all_questions",[&ctrl](const Request& req,Response& resp){
        string html;
        ctrl.AllQuestions(&html);//全部题目渲染成网页
        resp.set_content(html,"text/html; charset=utf-8");//将html内容返回
    });
  
    //2.用户根据题目编号,获取单个题目的内容
    svr.Get(R"(/question/(\d+))", [&ctrl](const Request &req, Response &resp){
        string number = req.matches[1];//拿到题目编号
        string html;
        ctrl.Question(number, &html);
        resp.set_content(html, "text/html; charset=utf-8");
    });

    // 3.用户提交代码，使用我们的判题功能(1. 每道题的测试用例 2. compile_and_run)
    svr.Post(R"(/judge/(\d+))", [&ctrl](const Request &req, Response &resp){
        std::string number = req.matches[1];
        std::string result_json;
        ctrl.Judge(number, req.body, &result_json);
        resp.set_content(result_json, "application/json;charset=utf-8");
        // resp.set_content("指定题目的判题: " + number, "text/plain; charset=utf-8");
    });
    
    svr.set_base_dir("./wwwroot");//设置根目录
    svr.listen("0.0.0.0", 8080);//监听8080端口号
    return 0;
}