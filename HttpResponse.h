//
//  HttpResponse.hpp
//  httpServer
//
//  Created by Iurii Vasurchak on 03.01.2026.
//

#ifndef HttpResponse_h
#define HttpResponse_h

#include <sys/socket.h>

#include <iostream>
#include <ctime>
// #include <format> // Requires C++20
#include <fstream>
#include <iomanip> // Required for std::put_time if used
#include <map>
#include <memory>
#include <shared_mutex>
#include <sys/stat.h>
#include <stdio.h>
#include <string>
#include <sstream>
#include <unordered_map>

#include "HttpReqData.h"
#if(true)
#include "drivers/drvsqlite3.h"
#ifndef Db
#define Db DrvSQLITE3
#endif
// #include "drivers/Test1Db.h"
// #define Db Base<Test1Db>
#endif

#define VK_MAX_HTTP_ERR 64

using std::cout;
using std::endl;
using std::string;
using std::getline;

struct endpoint{
    string type;
    string text;
};

enum class vkErrMode {ErrPage =1, ErrJSON =2};

class HttpResponse {
    
private:

    vkErrMode m_errMode{vkErrMode::ErrPage};

    mutable std::shared_mutex m_smtx;

    uint m_errno{0};

    std::array<const char[VK_MAX_HTTP_ERR], 5> m_errs{
        "",                                                     // 0 HTTP/1.1 200 OK
        "Page not found",                                       // 1 HTTP/1.1 404 Page not found
        "Data sending error: connection reset or interrupted",  // 2 HTTP/1.1 500 Internal Server Error
        "Database query error",                                 // 3 HTTP/1.1 500 Internal Server Error
        "Request parser error",                                 // 4 HTTP/1.1 500 Internal Server Error
    };

    std::unordered_map<string, endpoint> m_endPoints;
    // std::unique_ptr<Db> m_db;
    Db* m_dbDrv;        // static

    const string m_rootPage{"html/root.html"};
    const string m_err404Page{"html/404.html"};
    const string m_err500Page{"html/500.html"};

protected:
    bool sendSQL(int sockfd, const string& sql, const std::vector<std::string>& args = std::vector<std::string>());
    bool sendHTML(int sockfd, const string& file);
    bool sendString(int sockfd, const string&);
    bool sendErr(int sockfd, uint  err);
    bool sendErrJSON(int sockfd, uint  err, string);

    void setErrno(int no) {
        std::unique_lock<std::shared_mutex> lock(m_smtx);
        m_errno = no;
    }

    string crntDate() const {
        auto now = std::time(nullptr);
        char timeString[std::size("Sun, 06 Nov 1994 08:49:37 GMT")];
        std::strftime(std::data(timeString), std::size(timeString), "%c %Z", std::gmtime(&now));
        return std::string("Date: ") +  timeString + "\r\n";
    }

    
public:
    HttpResponse() = delete;
    HttpResponse(Db* drv): m_dbDrv{drv}{
        // std::cout << "HttpResponse::constructor drv=" << m_dbDrv << "\n";
    }
    ~HttpResponse() noexcept = default;
    // HttpResponse(const HttpResponse&) = default;
    // HttpResponse& operator=(const HttpResponse&) = default;
    
    bool setEndpoints(const string& file);

    // bool reply( int socketfd, const std::vector<char>& request, ssize_t len );      // ssize_t = long
    bool reply( int socketfd,  HttpReqData&& req);

    const string lastError(uint err) const {
        std::shared_lock<std::shared_mutex> lock(m_smtx);
        if ( err < m_errs.size()) return m_errs.at(err);
        return std::string();
    }


};

#endif /* HttpResponse_h */
