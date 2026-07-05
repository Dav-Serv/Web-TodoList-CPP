/**
 * httplib_win.h — Minimal single-threaded HTTP/1.1 server (Winsock2 only)
 * Kompatibel dengan MinGW GCC 6.3+ dan semua compiler Windows.
 * Tidak membutuhkan std::thread, libpthread, atau OpenSSL.
 *
 * API subset yang diimplementasi:
 *   Server::Get, Post, Put, Delete, set_pre_routing_handler, listen
 *
 * Dibuat sebagai pengganti cpp-httplib untuk kompatibilitas Windows MinGW lama.
 */

#ifndef HTTPLIB_WIN_H
#define HTTPLIB_WIN_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <cctype>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

namespace httplib {

// ── Tipe dasar ────────────────────────────────────────────────────────────────

using Headers = std::multimap<std::string, std::string>;
using Params  = std::multimap<std::string, std::string>;

// ── URL-decode helper ─────────────────────────────────────────────────────────
inline std::string url_decode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int val = 0;
            for (int j = 1; j <= 2; ++j) {
                char c = s[i + j];
                val <<= 4;
                if (c >= '0' && c <= '9') val += c - '0';
                else if (c >= 'a' && c <= 'f') val += c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') val += c - 'A' + 10;
            }
            out += (char)val;
            i += 3;
        } else if (s[i] == '+') {
            out += ' ';
            ++i;
        } else {
            out += s[i++];
        }
    }
    return out;
}

// ── Request ───────────────────────────────────────────────────────────────────
struct Request {
    std::string method;
    std::string path;       // path tanpa query string
    std::string raw_path;   // path lengkap termasuk ?query
    std::string body;
    Headers     headers;
    Params      params;     // query string params
    std::smatch matches;    // regex capture groups

    bool has_param(const std::string& key) const {
        return params.find(key) != params.end();
    }

    std::string get_param_value(const std::string& key) const {
        auto it = params.find(key);
        return it != params.end() ? it->second : "";
    }
};

// ── Response ──────────────────────────────────────────────────────────────────
struct Response {
    int    status = 200;
    std::string content_type;
    std::string body;
    Headers     headers;

    void set_content(const std::string& body_, const std::string& ct) {
        body = body_;
        content_type = ct;
    }

    void set_header(const std::string& key, const std::string& val) {
        headers.emplace(key, val);
    }
};

// ── Handler & pre-routing ─────────────────────────────────────────────────────
using Handler = std::function<void(const Request&, Response&)>;

struct Server {
    enum class HandlerResponse { Handled, Unhandled };
    using PreRoutingHandler = std::function<HandlerResponse(const Request&, Response&)>;

private:
    struct Route {
        std::string  method;
        std::regex   pattern;
        std::string  raw_pattern;
        Handler      handler;
    };

    std::vector<Route>   routes_;
    PreRoutingHandler    pre_routing_;

    // ── Parse query string ────────────────────────────────────────────────
    static Params parse_query(const std::string& qs) {
        Params out;
        if (qs.empty()) return out;
        std::istringstream ss(qs);
        std::string token;
        while (std::getline(ss, token, '&')) {
            auto eq = token.find('=');
            if (eq == std::string::npos) {
                out.emplace(url_decode(token), "");
            } else {
                out.emplace(url_decode(token.substr(0, eq)),
                            url_decode(token.substr(eq + 1)));
            }
        }
        return out;
    }

    // ── Parse satu HTTP request dari raw string ───────────────────────────
    static bool parse_request(const std::string& raw, Request& req) {
        std::istringstream ss(raw);
        std::string line;

        // Request line
        if (!std::getline(ss, line)) return false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream rl(line);
        std::string version;
        rl >> req.method >> req.raw_path >> version;
        if (req.method.empty() || req.raw_path.empty()) return false;

        // Pisahkan path dan query
        auto qpos = req.raw_path.find('?');
        if (qpos != std::string::npos) {
            req.path   = req.raw_path.substr(0, qpos);
            req.params = parse_query(req.raw_path.substr(qpos + 1));
        } else {
            req.path = req.raw_path;
        }

        // Headers
        int content_length = 0;
        while (std::getline(ss, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) break;
            auto colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = line.substr(0, colon);
                std::string val = line.substr(colon + 1);
                while (!val.empty() && (val.front() == ' ' || val.front() == '\t'))
                    val.erase(val.begin());
                // lowercase key for lookup
                std::string lkey = key;
                for (char& c : lkey) c = (char)tolower((unsigned char)c);
                if (lkey == "content-length") {
                    try { content_length = std::stoi(val); } catch (...) {}
                }
                req.headers.emplace(key, val);
            }
        }

        // Body
        if (content_length > 0) {
            req.body.resize(content_length);
            ss.read(&req.body[0], content_length);
        }

        return true;
    }

    // ── Bangun respons HTTP ───────────────────────────────────────────────
    static std::string build_response(const Response& res) {
        static const std::map<int,std::string> STATUS_TEXT = {
            {200,"OK"},{201,"Created"},{204,"No Content"},
            {400,"Bad Request"},{404,"Not Found"},{500,"Internal Server Error"}
        };
        auto it = STATUS_TEXT.find(res.status);
        std::string status_text = it != STATUS_TEXT.end() ? it->second : "OK";

        std::ostringstream out;
        out << "HTTP/1.1 " << res.status << " " << status_text << "\r\n";
        out << "Content-Type: " << (res.content_type.empty() ? "text/plain" : res.content_type) << "\r\n";
        out << "Content-Length: " << res.body.size() << "\r\n";
        out << "Connection: close\r\n";
        for (auto& h : res.headers) {
            out << h.first << ": " << h.second << "\r\n";
        }
        out << "\r\n";
        out << res.body;
        return out.str();
    }

    // ── Terima satu request lengkap (dengan timeout) ──────────────────────
    static std::string recv_request(SOCKET sock) {
        std::string buf;
        buf.reserve(4096);
        char tmp[4096];

        // Set receive timeout 5 detik
        int timeout_ms = 5000;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                   (const char*)&timeout_ms, sizeof(timeout_ms));

        // Baca sampai header selesai (\r\n\r\n)
        while (true) {
            int n = recv(sock, tmp, sizeof(tmp), 0);
            if (n <= 0) break;
            buf.append(tmp, n);
            // Cek apakah header sudah lengkap
            auto header_end = buf.find("\r\n\r\n");
            if (header_end == std::string::npos) continue;

            // Cek Content-Length untuk body
            int content_length = 0;
            std::string header_part = buf.substr(0, header_end);
            std::string lheader = header_part;
            for (char& c : lheader) c = (char)tolower((unsigned char)c);
            auto cl_pos = lheader.find("content-length:");
            if (cl_pos != std::string::npos) {
                auto val_start = cl_pos + 15;
                while (val_start < lheader.size() && lheader[val_start] == ' ')
                    ++val_start;
                auto val_end = lheader.find("\r\n", val_start);
                try {
                    content_length = std::stoi(lheader.substr(val_start, val_end - val_start));
                } catch (...) {}
            }

            size_t body_received = buf.size() - (header_end + 4);
            // Baca sisa body jika belum lengkap
            while ((int)body_received < content_length) {
                int m = recv(sock, tmp, sizeof(tmp), 0);
                if (m <= 0) break;
                buf.append(tmp, m);
                body_received += m;
            }
            break;
        }
        return buf;
    }

    // ── Handle satu koneksi ───────────────────────────────────────────────
    void handle_connection(SOCKET client) {
        std::string raw = recv_request(client);
        if (raw.empty()) {
            closesocket(client);
            return;
        }

        Request req;
        Response res;

        if (!parse_request(raw, req)) {
            res.status = 400;
            res.set_content("{\"error\":\"bad request\"}", "application/json");
            std::string resp = build_response(res);
            send(client, resp.c_str(), (int)resp.size(), 0);
            closesocket(client);
            return;
        }

        // Pre-routing handler (CORS, dll)
        if (pre_routing_) {
            auto hr = pre_routing_(req, res);
            if (hr == HandlerResponse::Handled) {
                std::string resp = build_response(res);
                send(client, resp.c_str(), (int)resp.size(), 0);
                closesocket(client);
                return;
            }
        }

        // Route matching
        bool matched = false;
        for (auto& route : routes_) {
            if (route.method != req.method) continue;
            std::smatch m;
            if (std::regex_match(req.path, m, route.pattern)) {
                req.matches = m;
                route.handler(req, res);
                matched = true;
                break;
            }
        }

        if (!matched) {
            res.status = 404;
            res.set_content("{\"error\":\"not found\"}", "application/json");
        }

        std::string resp = build_response(res);
        send(client, resp.c_str(), (int)resp.size(), 0);
        closesocket(client);
    }

public:
    void set_pre_routing_handler(PreRoutingHandler h) {
        pre_routing_ = h;
    }

    void Get(const std::string& pattern, Handler h) {
        routes_.push_back({"GET", std::regex(pattern), pattern, h});
    }

    void Post(const std::string& pattern, Handler h) {
        routes_.push_back({"POST", std::regex(pattern), pattern, h});
    }

    void Put(const std::string& pattern, Handler h) {
        routes_.push_back({"PUT", std::regex(pattern), pattern, h});
    }

    void Delete(const std::string& pattern, Handler h) {
        routes_.push_back({"DELETE", std::regex(pattern), pattern, h});
    }

    bool listen(const std::string& host, int port) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            std::cerr << "WSAStartup gagal\n";
            return false;
        }

        SOCKET server_sock = socket(AF_INET, SOCK_STREAM, 0);
        if (server_sock == INVALID_SOCKET) {
            std::cerr << "Gagal membuat socket\n";
            WSACleanup();
            return false;
        }

        // Izinkan reuse address
        int opt = 1;
        setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR,
                   (const char*)&opt, sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family      = AF_INET;
        addr.sin_port        = htons((u_short)port);
        addr.sin_addr.s_addr = INADDR_ANY;

        if (bind(server_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            std::cerr << "Bind gagal. Port " << port << " mungkin sudah digunakan.\n";
            closesocket(server_sock);
            WSACleanup();
            return false;
        }

        if (::listen(server_sock, SOMAXCONN) == SOCKET_ERROR) {
            std::cerr << "Listen gagal\n";
            closesocket(server_sock);
            WSACleanup();
            return false;
        }

        // Accept loop (single-threaded, cukup untuk development)
        while (true) {
            sockaddr_in client_addr{};
            int addr_len = sizeof(client_addr);
            SOCKET client = accept(server_sock, (sockaddr*)&client_addr, &addr_len);
            if (client == INVALID_SOCKET) {
                int err = WSAGetLastError();
                if (err == WSAEINTR) break; // shutdown
                std::cerr << "Accept error: " << err << "\n";
                continue;
            }
            handle_connection(client);
        }

        closesocket(server_sock);
        WSACleanup();
        return true;
    }
};

} // namespace httplib

#endif // HTTPLIB_WIN_H
