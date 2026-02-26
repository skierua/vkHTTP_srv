//
//  HttpResponse.cpp
//  httpServer
//
//  Created by Iurii Vasurchak on 03.01.2026.
//

#include "HttpResponse.h"

bool HttpResponse::setEndpoints(const string &file)
{
    m_endPoints["/"] = endpoint{"html", "root.html"};
    // m_endPoints["/about"] = endpoint{"html", "about.html"};

    std::ifstream epstream(file, std::ios_base::in);
    string line;
    // cout << "#187g test1Db::query" << "\n";

    if (!epstream.is_open()) {
        cout << "HttpResponse::setEndpoints NOT OPEN" << "\n";
        return false;
    }
    string epath, etype, etext;
    string data_name, data_val;

    while (getline(epstream, line)) {
        if (line.size() == 0) continue;
        size_t pos{0}, prev{0};
        // while (pos < line.size()) {
            // cout << line << " size=" << line.size() << "\n";
            // for( ; pos < line.size(); ++pos){
            //     if (line[pos] == '\n') cout << "YES pos =" << pos << " size=" << line.size() << "\n";
            // }
            for( ; pos < line.size() && line[pos] == ' '; ++pos){}
            if (pos == line.size() || line[pos] == '#') continue;
            prev = pos;
            for( ; pos < line.size() && line[pos] != ':'; ++pos){}
            data_name = line.substr(prev, pos - prev);
            // cout << line.substr(prev, pos - prev)  << " === ";
            ++pos;
            for( ; pos < line.size() && line[pos] == ' '; ++pos){}
            data_val = line.substr(pos);
            // cout << "{" << line.substr(pos) << "}"  << "\n";
            ++pos;
            if (data_name.compare("endpoint") == 0) {
                // cout << " YES ";
                if (!etype.empty() && !etext.empty() && !epath.empty()){
                    m_endPoints[epath] = endpoint{etype, etext};
                }
                epath = ""; etype = ""; etext = "";
            }
            else if (data_name.compare("path") == 0) epath = data_val;
            else if (data_name.compare("type") == 0) etype = data_val;
            else if (data_name.compare("text") == 0) etext = data_val;
        // }

    }
    if (!etype.empty() && !etext.empty() && !epath.empty()){
        m_endPoints[epath] = endpoint{etype, etext};
    }
    // for (auto& v: m_endPoints) {
    //     cout << " path:" << v.first
    //         << " type:" << v.second.type
    //         <<" text:" << v.second.text << "\n";
    // }
    return true;
}

/*bool HttpResponse::reply( int sockfd, const std::vector<char>& request, ssize_t len ){
    // std::cout << "HttpResponse::reply \n";
    // for (auto& v: request) std::cout << v;
    // std::cout << "\n";

    // return sendErr(sockfd,2);

    HttpReqData req;
    if (!req.parse(request, len)){
        // TODO error handle
        return sendErr(sockfd, 4);
    }

    if (m_endPoints.find(req.path()) != m_endPoints.end()){
        if (m_endPoints[req.path()].type.compare("sql") == 0)
            return sendSQL(sockfd, m_endPoints[req.path()].text, req.query());
        else if (m_endPoints[req.path()].type.compare("html") == 0)
            return sendHTML(sockfd, m_endPoints[req.path()].text);

    } else {
        // error
        return sendErr(sockfd, 1);
    }
    return true;
} */

bool HttpResponse::reply(int sockfd,  HttpReqData &&req){

    if (m_endPoints.find(req.path()) != m_endPoints.end()){
        if (m_endPoints[req.path()].type.compare("sql") == 0)
            return sendSQL(sockfd, m_endPoints[req.path()].text, req.query());
        else if (m_endPoints[req.path()].type.compare("html") == 0)
            return sendHTML(sockfd, m_endPoints[req.path()].text);

    } else {
        // error
        return sendErr(sockfd, 1);
    }
    return true;
}

bool HttpResponse::sendSQL(int sockfd, const string& sql, const std::vector<std::string>& args)
{
    // std::cout << "HttpResponse::sendSQL args=" << &args << "\n";
    string jsdata;

    // bool res = m_dbDrv->exec(jsdata, sql);

    bool res = m_dbDrv->query(jsdata, sql, args);

    // bool res = m_dbDrv->query(jsdata, sql);
    if (!res) {
        return sendErr(sockfd, 3);
    }

    jsdata += "\r\n";
    // auto now = std::time(nullptr);
    // char timeString[std::size("Sun, 06 Nov 1994 08:49:37 GMT")];
    // std::strftime(std::data(timeString), std::size(timeString), "%c %Z", std::gmtime(&now));

    std::string header;
    header = "HTTP/1.1 200 OK\r\n";
    header += crntDate();
    header += "Content-Length: " + std::to_string(jsdata.size()) + "\r\n";
    header += "Content-Type: application/json; charset=UTF-8\r\n";
    header += "Connection: close\r\n";
    header += "\r\n";

    if (sendString(sockfd, header)){
        return sendString(sockfd, jsdata);
    } else return false;

}

bool HttpResponse::sendHTML(int sockfd, const string &file)
{
    struct stat st;
    if (stat(file.c_str(), &st) != 0) {
        setErrno(1);
        return sendErr(sockfd, 1);
    }
    // long fileSize = st.st_size;

    long bytesTotal{0};
    std::string header;
    std::ifstream html_stream(file, std::ios::binary);
    if (html_stream.is_open()) {
        header = "HTTP/1.1 200 OK\r\n";
        header += crntDate();
        header += "Content-Length: " + std::to_string(st.st_size ) + "\r\n";
        header += "Content-Type: text/html; charset=UTF-8\r\n";
        header += "Connection: close\r\n";
        header += "\r\n";

        // cout << "#24d HttpResponse::respHTML STREAM IS OPEN" << "\n";
        // while (!html_stream.eof() ) header << html_stream.get();
        // header << "\r\n";
        // cout << html_stream.get() << "\n";

        if (sendString(sockfd, header)){
            char buffer[4096]{'\0'};
            bool ok{true};
            while (html_stream.read(buffer, sizeof(buffer)) || html_stream.gcount() > 0) {
                long bytesSent = send(sockfd, buffer, html_stream.gcount(), 0);
                bytesTotal += bytesSent;
                if (bytesSent < 0) {
                    setErrno(2);
                    ok = false;
                    break; // Error handling
                }
            }
            return ok;
        } else return false;

    } else {
        sendErr(sockfd, 2);
    }

    return true;
}

bool HttpResponse::sendString(int sockfd, const string & strToSend)
{
    const char* ptr = strToSend.data();
    size_t remain = strToSend.size();
    while (remain > 0) {
        // MSG_NOSIGNAL prevents crash if the connection dropped
        ssize_t bytesSend = send(sockfd, ptr, remain, MSG_NOSIGNAL);

        if (bytesSend == -1) {
            // Handle error (e.g., connection reset or interrupted)
            return false;
        }

        ptr += bytesSend;
        remain -= bytesSend;
    }
    return true;
}

bool HttpResponse::sendErr(int sockfd, uint err)
{
    string page;
    string errHTTP;
    switch (err) {
    case 1:
        page = m_err404Page;
        errHTTP = "HTTP/1.1 404 Page not found";
        break;
    case 2:
    case 3:
        page = m_err500Page;
        errHTTP = "HTTP/1.1 500 Internal Server Error";
        break;
    case 0:
        page = m_rootPage;
        errHTTP = "HTTP/1.1 200 OK";
    default:
        page = m_err404Page;
        errHTTP = "HTTP/1.1 404 Page not found";
        break;
    }

    if (m_errMode == vkErrMode::ErrPage) {

        // if (err.compare("500") == 0) page = m_err500Page;
        // else page = m_err404Page;

        struct stat st;
        if (stat(page.c_str(), &st) != 0) {
            setErrno(1);
            return sendErrJSON(sockfd, 1, errHTTP);
        }

        setErrno(err);
        std::ifstream html_stream(page, std::ios::binary);
        if (html_stream.is_open()) {
            // header = "HTTP/1.1 200 OK\r\n";
            string header = errHTTP + "\r\n";
            header += crntDate();
            header += "Content-Length: " + std::to_string(st.st_size ) + "\r\n";
            header += "Content-Type: text/html; charset=UTF-8\r\n";
            header += "Connection: close\r\n";
            header += "\r\n";

            if (sendString(sockfd, header)){
                char buffer[4096]{'\0'};
                bool ok{true};
                while (html_stream.read(buffer, sizeof(buffer)) || html_stream.gcount() > 0) {
                    long bytesSent = send(sockfd, buffer, html_stream.gcount(), 0);
                    if (bytesSent < 0) {
                        setErrno(2);
                        ok = false;
                        break; // Error handling
                    }
                }
                return ok;
            } else return false;
        }
    } else {
        return sendErrJSON(sockfd, err, errHTTP);
    }

}

bool HttpResponse::sendErrJSON(int sockfd, uint err, string errHTTP)
{
    string jsdata =  "{ \"err\":1, \"errstr\":\"" + lastError(err)
                    + "\", \"rslt\":[]}\r\n";
    std::string header;
    header = "HTTP/1.1 500 Internal Server Error\r\n";
    header += crntDate();
    header += "Content-Length: " + std::to_string(jsdata.size()) + "\r\n";
    header += "Content-Type: application/json; charset=UTF-8\r\n";
    header += "Connection: close\r\n";
    header += "\r\n";

    if (sendString(sockfd, header)){
        return sendString(sockfd, jsdata);
    } else return false;

}
