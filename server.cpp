/**
 * server.cpp — HTTP REST API untuk Todo List App
 * Menggunakan cpp-httplib (header-only) + logika dari Tasks.cpp
 *
 * Endpoint:
 *   GET    /api/tasks              — Ambil semua tugas
 *   POST   /api/tasks              — Tambah tugas baru        { title, category }
 *   PUT    /api/tasks/:id/complete — Tandai selesai/aktif     { isCompleted }
 *   DELETE /api/tasks/:id          — Hapus tugas (push undo stack)
 *   POST   /api/tasks/undo         — Undo hapus terakhir
 *   GET    /api/tasks/sort         — Sort by status (belum selesai dulu)
 *   GET    /api/tasks/search?q=    — Cari tugas by nama
 *   GET    /api/tasks/recommend    — Queue rekomendasi kerja
 *   GET    /api/favorites          — Ambil semua kategori favorit
 *   POST   /api/favorites          — Tambah kategori favorit  { category }
 */

// #define CPPHTTPLIB_OPENSSL_SUPPORT 0
#include "httplib.h"
#include "Tasks/Tasks.hpp"
#include <sstream>
#include <string>

using namespace std;

// ============================================================
// HELPER: Escape string untuk JSON
// ============================================================
static string jsonEscape(const string& s) {
    string out;
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;
        }
    }
    return out;
}

// ============================================================
// HELPER: Satu node Tasks → JSON string
// ============================================================
static string taskToJson(Tasks* t) {
    ostringstream ss;
    ss << "{"
       << "\"id\":"          << t->id          << ","
       << "\"title\":\""     << jsonEscape(t->title)    << "\","
       << "\"category\":\"" << jsonEscape(t->category) << "\","
       << "\"isCompleted\":" << (t->isCompleted ? "true" : "false")
       << "}";
    return ss.str();
}

// ============================================================
// HELPER: Seluruh linked list → JSON array string
// ============================================================
static string tasksToJsonArray(Tasks* first) {
    string result = "[";
    Tasks* cur = first;
    bool isFirst = true;
    while (cur != nullptr) {
        if (!isFirst) result += ",";
        result += taskToJson(cur);
        isFirst = false;
        cur = cur->nextTask;
    }
    result += "]";
    return result;
}

// ============================================================
// HELPER: Parse nilai dari JSON sederhana key:"value" / key:value
// ============================================================
static string parseJsonString(const string& body, const string& key) {
    // Cari "key":"value"
    string search = "\"" + key + "\"";
    size_t pos = body.find(search);
    if (pos == string::npos) return "";
    pos = body.find(":", pos + search.size());
    if (pos == string::npos) return "";
    pos++; // lewati ':'
    // Skip spasi
    while (pos < body.size() && (body[pos] == ' ' || body[pos] == '\t')) pos++;
    if (pos >= body.size()) return "";

    if (body[pos] == '"') {
        // String value
        pos++;
        string val;
        while (pos < body.size() && body[pos] != '"') {
            if (body[pos] == '\\' && pos + 1 < body.size()) {
                pos++;
                switch (body[pos]) {
                    case '"':  val += '"';  break;
                    case '\\': val += '\\'; break;
                    case 'n':  val += '\n'; break;
                    case 'r':  val += '\r'; break;
                    case 't':  val += '\t'; break;
                    default:   val += body[pos];
                }
            } else {
                val += body[pos];
            }
            pos++;
        }
        return val;
    } else {
        // Non-string (number / bool)
        string val;
        while (pos < body.size() && body[pos] != ',' && body[pos] != '}' && body[pos] != ' ') {
            val += body[pos++];
        }
        return val;
    }
}

// ============================================================
// STATE GLOBAL (sama persis seperti main.cpp)
// ============================================================
static Tasks*        todoList    = nullptr;
static StackTask*    undoHistory = nullptr;
static const string  FILENAME    = "data_todo.txt";

// Array statis kategori favorit (MAX 10, sesuai C++ asli)
static const int     MAX_ARRAY_SIZE = 10;
static FavoriteTask  favCategories[MAX_ARRAY_SIZE];
static int           currentArraySize = 0;

// ============================================================
// MAIN
// ============================================================
int main() {
    // Load data dari file (sama seperti main.cpp)
    loadTasksFromFile(todoList, FILENAME);

    httplib::Server svr;

    // ── CORS: izinkan request dari file:// dan localhost ──────
    svr.set_pre_routing_handler([](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin",  "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        if (req.method == "OPTIONS") {
            res.status = 204;
            return httplib::Server::HandlerResponse::Handled;
        }
        return httplib::Server::HandlerResponse::Unhandled;
    });

    // ── GET /api/tasks ────────────────────────────────────────
    svr.Get("/api/tasks", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(tasksToJsonArray(todoList), "application/json");
    });

    // ── POST /api/tasks ───────────────────────────────────────
    svr.Post("/api/tasks", [](const httplib::Request& req, httplib::Response& res) {
        string title    = parseJsonString(req.body, "title");
        string category = parseJsonString(req.body, "category");

        if (title.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"title wajib diisi\"}", "application/json");
            return;
        }
        if (category.empty()) category = "—";

        addTask(todoList, title, category);
        saveTasksToFile(todoList, FILENAME);

        // Kembalikan node yang baru ditambahkan (node terakhir)
        Tasks* cur = todoList;
        while (cur->nextTask != nullptr) cur = cur->nextTask;

        res.status = 201;
        res.set_content(taskToJson(cur), "application/json");
    });

    // ── PUT /api/tasks/:id/complete ───────────────────────────
    svr.Put(R"(/api/tasks/(\d+)/complete)", [](const httplib::Request& req, httplib::Response& res) {
        int id = stoi(req.matches[1]);
        string val = parseJsonString(req.body, "isCompleted");
        bool completed = (val == "true" || val == "1");

        // Gunakan markTaskCompleted dari Tasks.cpp, lalu override jika uncomplete
        Tasks* cur = todoList;
        bool found = false;
        while (cur != nullptr) {
            if (cur->id == id) {
                cur->isCompleted = completed;
                found = true;
                break;
            }
            cur = cur->nextTask;
        }

        if (!found) {
            res.status = 404;
            res.set_content("{\"error\":\"tugas tidak ditemukan\"}", "application/json");
            return;
        }

        saveTasksToFile(todoList, FILENAME);
        res.set_content(taskToJson(cur), "application/json");
    });

    // ── DELETE /api/tasks/:id ─────────────────────────────────
    svr.Delete(R"(/api/tasks/(\d+))", [](const httplib::Request& req, httplib::Response& res) {
        int id = stoi(req.matches[1]);

        if (!deleteTask(todoList, undoHistory, id)) {
            res.status = 404;
            res.set_content("{\"error\":\"tugas tidak ditemukan\"}", "application/json");
            return;
        }

        saveTasksToFile(todoList, FILENAME);
        res.set_content("{\"success\":true}", "application/json");
    });

    // ── POST /api/tasks/undo ──────────────────────────────────
    svr.Post("/api/tasks/undo", [](const httplib::Request&, httplib::Response& res) {
        if (undoHistory == nullptr) {
            res.status = 400;
            res.set_content("{\"error\":\"tidak ada riwayat hapus\"}", "application/json");
            return;
        }

        restoreDeletedTask(undoHistory, todoList);
        saveTasksToFile(todoList, FILENAME);
        res.set_content(tasksToJsonArray(todoList), "application/json");
    });

    // ── GET /api/tasks/sort ───────────────────────────────────
    svr.Get("/api/tasks/sort", [](const httplib::Request&, httplib::Response& res) {
        sortTasks(todoList);
        saveTasksToFile(todoList, FILENAME);
        res.set_content(tasksToJsonArray(todoList), "application/json");
    });

    // ── GET /api/tasks/search?q=keyword ──────────────────────
    svr.Get("/api/tasks/search", [](const httplib::Request& req, httplib::Response& res) {
        string keyword = req.has_param("q") ? req.get_param_value("q") : "";

        if (keyword.empty()) {
            res.set_content(tasksToJsonArray(todoList), "application/json");
            return;
        }

        // searchTask dari Tasks.cpp hanya return node pertama yang cocok.
        // Di sini kita iterasi sendiri agar semua hasil bisa dikembalikan.
        string result = "[";
        Tasks* cur = todoList;
        bool isFirst = true;
        while (cur != nullptr) {
            // Case-insensitive: konversi ke lowercase di C++
            string titleLower = cur->title;
            string kwLower    = keyword;
            for (char& c : titleLower) c = tolower((unsigned char)c);
            for (char& c : kwLower)    c = tolower((unsigned char)c);

            if (titleLower.find(kwLower) != string::npos) {
                if (!isFirst) result += ",";
                result += taskToJson(cur);
                isFirst = false;
            }
            cur = cur->nextTask;
        }
        result += "]";
        res.set_content(result, "application/json");
    });

    // ── GET /api/tasks/recommend ──────────────────────────────
    svr.Get("/api/tasks/recommend", [](const httplib::Request&, httplib::Response& res) {
        // Gunakan showWorkRecomendation dari Tasks.cpp → QueueTask linked list
        QueueTask* front = showWorkRecomendation(todoList);

        string result = "[";
        QueueTask* cur = front;
        bool isFirst = true;
        while (cur != nullptr) {
            if (!isFirst) result += ",";
            result += "{\"id\":" + to_string(cur->id)
                    + ",\"title\":\"" + jsonEscape(cur->title) + "\"}";
            isFirst = false;
            QueueTask* tmp = cur;
            cur = cur->behindTask;
            delete tmp; // cleanup queue nodes
        }
        result += "]";
        res.set_content(result, "application/json");
    });

    // ── GET /api/favorites ────────────────────────────────────
    svr.Get("/api/favorites", [](const httplib::Request&, httplib::Response& res) {
        string result = "[";
        for (int i = 0; i < currentArraySize; i++) {
            if (i > 0) result += ",";
            result += "{\"refId\":"       + to_string(favCategories[i].refId)
                    + ",\"taskCategory\":\"" + jsonEscape(favCategories[i].taskCategory) + "\"}";
        }
        result += "]";
        res.set_content(result, "application/json");
    });

    // ── POST /api/favorites ───────────────────────────────────
    svr.Post("/api/favorites", [](const httplib::Request& req, httplib::Response& res) {
        string category = parseJsonString(req.body, "category");

        if (category.empty()) {
            res.status = 400;
            res.set_content("{\"error\":\"category wajib diisi\"}", "application/json");
            return;
        }

        if (currentArraySize >= MAX_ARRAY_SIZE) {
            res.status = 400;
            res.set_content("{\"error\":\"kategori favorit sudah penuh (maks 10)\"}", "application/json");
            return;
        }

        // Cek duplikat
        for (int i = 0; i < currentArraySize; i++) {
            string a = favCategories[i].taskCategory;
            string b = category;
            for (char& c : a) c = tolower((unsigned char)c);
            for (char& c : b) c = tolower((unsigned char)c);
            if (a == b) {
                res.status = 400;
                res.set_content("{\"error\":\"kategori sudah ada\"}", "application/json");
                return;
            }
        }

        // Gunakan addFavoriteCategory dari Tasks.cpp
        addFavoriteCategory(favCategories, currentArraySize, MAX_ARRAY_SIZE, category);

        res.status = 201;
        res.set_content(
            "{\"refId\":"         + to_string(favCategories[currentArraySize-1].refId)
            + ",\"taskCategory\":\"" + jsonEscape(category) + "\"}",
            "application/json"
        );
    });

    cout << "========================================\n";
    cout << "  Todo List API Server running\n";
    cout << "  http://localhost:8080\n";
    cout << "  Tekan Ctrl+C untuk berhenti\n";
    cout << "========================================\n";

    svr.listen("0.0.0.0", 8080);
    return 0;
}
