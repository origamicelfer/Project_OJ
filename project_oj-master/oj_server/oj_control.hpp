#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cassert>
#include <mutex>
#include<algorithm>
#include<jsoncpp/json/json.h>

#include "../comm/log.hpp"
#include "../comm/util.hpp"
#include "../comm/httplib.h"
#include "oj_model.hpp"
#include "oj_view.hpp"

namespace ns_control
{
    using namespace ns_log;
    using namespace ns_util;
    using namespace ns_view;
    using namespace ns_model;
    using namespace httplib;

    // 提供服务的主机
    class Machine
    {
    public:
        string ip;     // 编译服务的ip
        int port;      // 编译服务的端口号
        uint64_t load; // 编译服务的负载
        mutex *mtx;    // 设置锁，保证线程安全;之所以设置为指针，是因为我们要传参
        // 而mutex对象在c++中规定是禁止拷贝的，所以我们用指针传参

    public:
        void IncLoad() // increase Load
        {
            if (mtx)
                mtx->lock(); // 上锁
            ++load;
            if (mtx)
                mtx->unlock(); // 释放锁
        }
        void DecLoad() // decrease Load
        {
            if (mtx)
                mtx->lock(); // 上锁
            --load;
            if (mtx)
                mtx->unlock(); // 释放锁
        }

        void ResetLoad()
        {
            if (mtx)
                mtx->lock(); // 上锁
            load = 0;
            if (mtx)
                mtx->unlock(); // 释放锁
        }
        // 获取主机负载
        uint64_t Load()
        {
            uint64_t _load = 0;
            if (mtx)
                mtx->lock(); // 上锁
            _load = load;
            if (mtx)
                mtx->unlock(); // 释放锁

            return _load;
        }
    };

    // 实现负载均衡模块
    class LoadBlance
    {
        const string service_machine = "./conf/service_machine.conf"; // 开放编译服务主机端口的配置文件
    private:
        vector<Machine> machines; // 所有可以提供编译服务的主机
        vector<int> online;       // 所有已经上线的主机id
        vector<int> offline;      // 所有已经离线的主机id
        mutex mtx;                // 保护锁，维护线程安全

     public:
        LoadBlance()
        {
            assert(LoadConf(service_machine));//一开始打开主机
            LOG(INFO) << "加载 " << service_machine << " 成功"
                      << "\n";
        }
        ~LoadBlance()
        {
        }
    public:
        bool LoadConf(const string &machine_conf)
        {
            // 1.打开主机配置文件
            ifstream in(machine_conf);
            if (!in.is_open())
            {
                LOG(ERROR) << "打开主机配置文件失败！\n";
                return false;
            }

            // 2.读取主机配置文件内容并分割字符串，将主机对象插入到上线主机队列
            string line;
            while (getline(in, line))
            {
                vector<string> tokens;
                StringUtil::SplitString(line, &tokens, ":");

                if (tokens.size() != 2)
                {
                    LOG(WARNING) << " 切分 " << line << " 失败"
                                 << "\n";
                    continue;
                }
                // 3.创建Machine对象，获取Machine属性
                Machine mc;
                mc.ip = tokens[0];
                mc.port = atoi(tokens[1].c_str());
                mc.load = 0; // 初始化为0
                mc.mtx = new mutex();

                // 4.插入到在线主机队列中
                online.push_back(machines.size());
                machines.push_back(mc);
            }

            // 5.关闭文件
            in.close();
            return true;
        }

        bool SmartChoice(int *id, Machine **m)
        {
            // 1.加锁保证线程安全
            mtx.lock();

            // 2.看看在线主机中是否为空
            if (online.size() == 0)
            {
                LOG(FATAL) << "所有后端编译主机都已离线,请联系工作人员重启主机\n";
                return false;
            }
            // 3.遍历所有主机，选取负载最小的主机

            *id = online[0];
            *m = &machines[online[0]];
            uint64_t min_load = machines[online[0]].Load();
            for (int i = 1; i < machines.size(); i++)
            {
                if (machines[online[i]].Load() < min_load)
                {
                    min_load = machines[online[i]].Load();
                    *id = online[i];
                    *m = &machines[online[i]];
                }
            }

            // 释放锁
            mtx.unlock();
            return true;
        }

        void OfflineMachine(int which)
        {
            mtx.lock();
            for (auto it = online.begin(); it != online.end(); it++)
            {
                if (*it == which)
                {
                    online.erase(it);
                    offline.push_back(which);
                    break;
                }
            }
            mtx.unlock();
        }

        void OnlineMachine()
        {
            mtx.lock();
            online.insert(online.end(), offline.begin(), offline.end());

            offline.erase(offline.begin(), offline.end());
            mtx.unlock();
            LOG(INFO) << "所有的主机已经上线！\n";
        }
        void ShowMachines()
        {
            mtx.lock();
            cout << "当前在线主机列表: ";
            for (auto &id : online)
            {
                cout << id << " ";
            }
            cout << endl;
            cout << "当前离线主机列表: ";
            for (auto &id : offline)
            {
                cout << id << " ";
            }
            cout << endl;
            mtx.unlock();
        }
    };

    class Control
    {
    private:
        Model model;//提供后台题目数据
        View view;//提供网页渲染功能
        LoadBlance load_blance;//提供负载均衡功能,在创建实例的同时，也在开启所有主机
    public:
        Control(){}
        ~Control(){}

    public:
        bool AllQuestions(string* html)
        {
            vector<struct Question> questions;
            bool ret = true;
            if(model.GetAllQuestions(&questions))
            {
                //获取题目信息成功，我们先对题号进行排序然后再渲染
                sort(questions.begin(),questions.end(),[](struct Question& q1,struct Question& q2){
                    int num1 = atoi(q1.number.c_str()),num2 = atoi(q2.number.c_str());
                    return num1<num2;
                });
                view.AllExpandHtml(questions,html);
                //cout<<*html<<endl;
                LOG(INFO)<<"获取题目信息成功,已渲染成网页\n";
            }
            else
            {
                *html = "获取题目失败, 形成题目列表失败";
                ret = false;
            }
            return ret;
        }

        bool Question(const string& number,string* html)
        {
             bool ret = true;
             struct Question q;
             if(model.GetOneQuetion(number,&q))
             {
                //渲染成网页
                view.OneExpandHtml(q,html);
             }
             else
             {
                *html = "获取题目编号"+number + "失败";
                ret = false;
             }
             return ret;
        }

        void Judge(const string& number,string in_json,string* out_json)
        {
            //1.获取题目信息
            struct Question q;
            model.GetOneQuetion(number,&q);

            //2.将in_json反序列化,得到客户的code和input信息
            Json::Reader reader;
            Json::Value in_value;
            reader.parse(in_json,in_value);
            string code = in_value["code"].asString();

            //3.拼接用户代码和测试用例代码，以及时间和空间复杂度,形成Json格式的compile代码
            Json::Value compile_value;
            compile_value["input"] = in_value["input"];
            compile_value["code"] = (code+"\n"+q.tail);
            compile_value["cpu_limit"] = q.cpu_limit;
            compile_value["mem_limit"] = q.mem_limit;
            Json::StyledWriter writer;
            string compile_code = writer.write(compile_value);//形成Json格式的compile代码

            //4.选择负载最低的主机进行编译和运行服务
            while(true)
            {
                int id = 0;
                Machine* m = nullptr;
                if(!load_blance.SmartChoice(&id,&m))//选取最佳主机
                {
                    break;
                }

                //客户端发起http请求
                Client client(m->ip,m->port);//初始化ip和port值，即客户端将访问这个ip和port的主机
                m->IncLoad();//因为增加了一个客户端访问，所以负载+1
                LOG(INFO) << " 选择主机成功, 主机id: " << id << " 详情: " << m->ip << ":" << m->port << " 当前主机的负载是: " << m->Load() << "\n";
                if(auto res = client.Post("/compile_run",compile_code,"application/json;charset=utf-8"))
                {
                    //Post参数：1.请求的url资源;2.要发送的数据body 3.header:包含了Content-Type等信息
                    //真正的编译和运行功能在哪里执行？在compile_server.cc文件中，服务端接收到客户端信息后执行的Start方法中！
                    if(res->status == 200)
                    {
                        //如果返回码是200，说明请求编译和运行成功
                        *out_json = res->body;//获取response
                        m->DecLoad();
                        LOG(INFO) << "请求编译和运行服务成功..." << "\n";
                        break;//完成后退出循环
                    }
                    else
                    {
                        LOG(ERROR)<<"请求编译和运行失败……"<<"\n";
                    }
                    m->DecLoad();
                }
                else
                {
                     //请求失败
                    LOG(ERROR) << " 当前请求的主机id: " << id << " 详情: " << m->ip << ":" << m->port << " 可能已经离线"<< "\n";
                    //打印在线和离线主机信息，仅仅是为了用来调试看看情况
                    load_blance.OfflineMachine(id);
                    load_blance.ShowMachines(); 

                    //请求失败，则接下来继续选择主机
                }
            }
            


        }

         void RecoveryMachine()
        {
            load_blance.OnlineMachine();
        }
    };
}