//
//  HttpReqData.hpp
//  httpServer
//
//  Created by Iurii Vasurchak on 30.12.2025.
//

#ifndef HttpReqData_h
#define HttpReqData_h

#include <iostream>
#include <stdio.h>
#include <string>
#include <sstream>
#include <unordered_map>

// rangs is not supported
//#include <ranges>
//#include <string_view>

using std::cout;
using std::endl;
using std::string;
using std::getline;

class HttpReqData {
private:
    std::string m_scheme{""};   // HTTP1.1, ...
    std::string m_method{""};   // GET, ...
    std::string m_path{""};     // /path from /(include) to ?(exclude)
    std::string m_host{""};     // host:port
    std::unordered_map<std::string, std::string> m_query;
    std::unordered_map<std::string, std::string> m_attr;    // request attributes(headers)
//    std::string m_{""};

public:
    HttpReqData() = default;
    // HttpReqData( const char *buffer);

    ~HttpReqData() noexcept = default;
    HttpReqData(const HttpReqData&) = default;
    HttpReqData& operator=(const HttpReqData&) = default;
    HttpReqData(HttpReqData&&) = default;
    HttpReqData& operator=(HttpReqData&&) = default;

    // bool parse( const char *buffer);
    bool parse( const std::vector<char>& buffer);

    const string& scheme() const { return m_scheme; }
    const string& method() const { return m_method; }
    const string& path() const { return m_path; }
    const string& host() const { return m_host; }
    std::vector<std::string> query() const {
        // for (auto& v: m_query) std::cout << "HttpReqData query f=" << v.first << " s=" << v.second << "\n";
        std::vector<std::string> bind;
        for (auto& v: m_query) {
            if (startWith(v.first, "bind")) bind.push_back(v.second);
        }
        // for (auto& v: bind) std::cout << "HttpReqData query v=" << v << "\n";
        return std::move(bind);
    }

protected:
    void setQuery(const string& );
    void toConsole() const;
    bool startWith(const string& source, const string& temp) const{
        return source.substr(0,temp.size()).compare(temp) == 0;
    }
    
};

#endif /* HttpReqData_h */
