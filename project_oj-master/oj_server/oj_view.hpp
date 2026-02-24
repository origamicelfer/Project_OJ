#pragma once 

#include<iostream>
#include<string>
#include<ctemplate/template.h>

#include"oj_model.hpp"



namespace ns_view
{
    using namespace ns_model;

    const string template_path = "./template_html/";

    class View
    {
    public:
        View(){}
        ~View(){}

        void AllExpandHtml(const vector<struct Question>& questions,string* html)
        {
            //要渲染的内容主要有：1.题目的编号 2.题目的标题 3.题目的难度
            //1.获取即将要渲染网页的文件路径
            string src_html = template_path + "all_questions.html";

            //2.遍历所有题目，将题目属性提取形成数字典，然后添加要渲染的数字典队列中
            ctemplate::TemplateDictionary root("all_questions");
            for(auto& q:questions)
            {
                ctemplate::TemplateDictionary* sub = root.AddSectionDictionary("question_list");//这个question_list很重要,是html代码中要渲染部分的标识符区域
                sub->SetValue("number",q.number);
                sub->SetValue("title",q.title);
                sub->SetValue("star",q.star);
            }

            //3.获取即将被渲染的html Template对象
            ctemplate::Template* tpl = ctemplate::Template::GetTemplate(src_html,ctemplate::DO_NOT_STRIP);

            //4.开始渲染网页
            tpl->Expand(html,&root);
        }

        void OneExpandHtml(const struct Question& q,string* html)
        {
            //要渲染的内容：1.题目编号 2.题目标题 3.题目难度 4.题目描述 5.题目的预置代码
            
            //1.获取即将要被渲染网页的路径
            string src_html = template_path + "one_question.html";
            //2.形成数字典
            ctemplate::TemplateDictionary root("one_question");
            root.SetValue("number",q.number);
            root.SetValue("title",q.title);
            root.SetValue("star",q.star);
            root.SetValue("desc",q.desc);
            root.SetValue("pre_code",q.header);
            
            //3.获取即将被渲染的html Template对象
            ctemplate::Template* tpl = ctemplate::Template::GetTemplate(src_html,ctemplate::DO_NOT_STRIP);

            //4.开始渲染
            tpl->Expand(html,&root);
        }
    };
}