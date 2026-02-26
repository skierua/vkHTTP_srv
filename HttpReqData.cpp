//
//  HttpReqData.cpp
//  httpServer
//
//  Created by Iurii Vasurchak on 30.12.2025.
//

#include "HttpReqData.h"

bool HttpReqData::parse(const std::vector<char>& buffer){

    std::stringstream request;
    // for (auto i{0}; i < len; ++i) request << buffer[i];
    request << buffer.data();
    // std::cout << "HttpReqData::parse #8weu3 len=" << len << " \n" << request.rdbuf() << " \n";
    string line;
    getline(request, line);
    if (startWith(line, "GET")) {  // GET request
        m_method = "GET";
        size_t sta = line.find("/");
        size_t fin = line.find(" ", sta);
        if (fin != line.npos){
            m_scheme = line.substr(fin +1);
            string tmp = line.substr(sta, fin - sta);
            m_path = tmp.substr(0, tmp.find("?"));
            string query = tmp.substr(tmp.find("?") +1);
            setQuery(query);
//            cout << " query=" << query << endl;
        }
        getline(request, line);
        if (startWith(line, "Host")){
            auto pos = line.find(":");
            ++pos;
            for ( ; pos < line.size() && line[pos] == ' '; ++pos) {}
            if (pos < line.size()) m_host = line.substr(pos);
        }
        
        while (getline(request, line)){
            auto pos = line.find(":");
            if (pos == line.npos) continue;
            const string attr = line.substr(0, pos);
            ++pos;
            for ( ; pos < line.size() && line[pos] == ' '; ++pos) {}
            if (pos < line.size()) m_attr[attr] = line.substr(pos);
       }
        return true;
    }

    return false;
//    toConsole();
}

void HttpReqData::setQuery(const string& qstr){
    if (qstr.size() < 1) return;
    size_t sta{0}, fin{0};
    while (sta < qstr.size()){
        fin = qstr.find("&", sta);
        if (sta < fin){
            string cur = qstr.substr(sta, fin - sta);
            size_t pos = cur.find("=");
            if (pos != cur.npos) m_query[cur.substr(0, pos)] = cur.substr(pos +1);
        }
        sta = (fin == qstr.npos ? fin : fin +1);
    }
    
}

void HttpReqData::toConsole() const {
    cout << "HttpReqData::toConsole()"
    << "\npath " << m_path
    << "\nscheme " << m_scheme
    << "\nhost " << m_host
    << "\nquery ";
    for (auto& v: m_query) cout << v.first << "=" << v.second << ",";
    cout << "\nattributes \n";
    for (auto& v: m_attr) cout << v.first << "=" << v.second << "\n";
   cout << endl;
}
