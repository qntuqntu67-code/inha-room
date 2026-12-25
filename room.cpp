#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <regex>
#include <string>
#include <windows.h>
using namespace std;

const string PAGE = "https://www.inha.ac.kr/kr/1080/subview.do";
const string CURL = "curl -sS -L --http1.1 --max-time 15 "
"-A \"Mozilla/5.0 (Windows NT 10.0; Win64; x64) Chrome/130.0 Safari/537.36\" "
"-c cookies.txt -b cookies.txt ";

string fetch(const string& code) {
    string cmd = CURL + "-e " + PAGE +
        " --data-urlencode \"siteId=kr\" "
        "--data-urlencode \"layout=UjSrsbOBtP1IStCJqN%2BbZA%3D%3D\" "
        "--data-urlencode \"codeE=" + code + "\" "
        "https://www.inha.ac.kr/facility/kr/list.do";
    FILE* p = _popen(cmd.c_str(), "r");
    if (!p) return "";
    string out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), p)) > 0) out.append(buf, n);
    _pclose(p);
    return out;
}

int toMin(const string& t) { return stoi(t.substr(0, 2)) * 60 + stoi(t.substr(2)); }

// 30분 단위 26칸: '1' 예약, '0' 비어 있음
string getSlots(const string& html, const string& date) {
    string slots(26, '0');
    regex re(R"((\d{8})\s*~\s*(\d{8})\s+(\d{4})\s*~\s*(\d{4}))");
    for (sregex_iterator it(html.begin(), html.end(), re), end; it != end; ++it) {
        const smatch& m = *it;
        if (date < m[1].str() || date > m[2].str()) continue;
        int s = toMin(m[3]), e = toMin(m[4]);
        for (int i = 0; i < 26; i++) {
            int slot = 540 + i * 30;
            if (s < slot + 30 && e > slot) slots[i] = '1';
        }
    }
    return "\"" + slots + "\"";
}

int main() {
    SetConsoleOutputCP(CP_UTF8);

    time_t now = time(nullptr);
    tm t;
    localtime_s(&t, &now);
    char date[9], updated[6];
    strftime(date, sizeof(date), "%Y%m%d", &t);
    strftime(updated, sizeof(updated), "%H:%M", &t);

    system((CURL + "-o NUL " + PAGE).c_str());

    ofstream f("data.js");
    f << "const DATA={\"date\":\"" << date << "\",\"updated\":\"" << updated << "\",\"rooms\":[";

    bool first = true;
    auto add = [&](const string& name, const string& code) {
        if (!first) f << ",";
        first = false;
        f << "\n{\"name\":\"" << name << "\",\"days\":";
        string html = fetch(code);
        if (html.find("<table") == string::npos) f << "null";
        else {
            f << "{";
            for (int i = 0; i < 31; i++) {
                tm d = t;
                d.tm_mday += i;
                d.tm_hour = 12;
                mktime(&d);
                char day[9];
                strftime(day, sizeof(day), "%Y%m%d", &d);
                f << (i ? "," : "") << "\"" << day << "\":" << getSlots(html, day);
            }
            f << "}";
        }
        f << "}";
        cout << name << " 완료\n";
        };

    for (char c = 'A'; c <= 'G'; c++) add(string("해동 ") + c, string("2") + c);
    add("라운지", "2H");
    for (char c = 'A'; c <= 'G'; c++) add(string("인문 ") + c, string("1") + c);

    f << "\n]};\n";
    cout << "data.js 저장 끝\n";
}
