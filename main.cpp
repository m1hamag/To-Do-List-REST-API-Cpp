#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <memory>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

#include "httplib.h"
#include "json.hpp"

using json = nlohmann::json;


// 1. DOMAIN LAYER (Models)

struct Task {
    int id;
    std::string title;
    bool completed;
};


// 2. DATA ACCESS LAYER (Repository Pattern)
// This class abstracts how tasks are stored.
// Right now it's in-memory, but you can easily swap it for SQLite later.
class TaskRepository {
private:
    std::unordered_map<int, Task> db_;
    int current_id_ = 1;
    std::mutex mtx_; // Thread-safety for concurrent HTTP requests

public:
    Task create_task(const std::string& title) {
        std::lock_guard<std::mutex> lock(mtx_);
        Task new_task{current_id_++, title, false};
        db_[new_task.id] = new_task;
        return new_task;
    }

    std::vector<Task> get_all_tasks() {
        std::lock_guard<std::mutex> lock(mtx_);
        std::vector<Task> tasks;
        tasks.reserve(db_.size());
        for (const auto& pair : db_) {
            tasks.push_back(pair.second);
        }
        return tasks;
    }

    bool update_task(int id, const json& updates) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = db_.find(id);
        if (it == db_.end()) return false;

        if (updates.contains("title")) {
            it->second.title = updates["title"];
        }
        if (updates.contains("completed")) {
            it->second.completed = updates["completed"];
        }
        return true;
    }

    bool delete_task(int id) {
        std::lock_guard<std::mutex> lock(mtx_);
        return db_.erase(id) > 0;
    }
};

// 3. CONTROLLER LAYER (Routing & HTTP Logic)

class TaskController {
private:
    std::shared_ptr<TaskRepository> repo_;
    const std::string JSON_CONTENT_TYPE = "application/json; charset=utf-8";

public:
    // Dependency Injection
    explicit TaskController(std::shared_ptr<TaskRepository> repo) : repo_(std::move(repo)) {}

    void register_routes(httplib::Server& svr) {

        // GET /ping -> Health Check
        svr.Get("/ping", [&](const httplib::Request&, httplib::Response& res) {
            res.set_content(R"({"status": "OK", "message": "Server is running"})", JSON_CONTENT_TYPE);
        });

        // GET /tasks -> Get all tasks
        svr.Get("/tasks", [&](const httplib::Request&, httplib::Response& res) {
            auto tasks = repo_->get_all_tasks();
            json response = json::array();
            for (const auto& t : tasks) {
                response.push_back({{"id", t.id}, {"title", t.title}, {"completed", t.completed}});
            }
            res.set_content(response.dump(), JSON_CONTENT_TYPE);
        });

        // POST /tasks -> Create a new task
        svr.Post("/tasks", [&](const httplib::Request& req, httplib::Response& res) {
            try {
                auto body = json::parse(req.body);
                if (!body.contains("title") || body["title"].get<std::string>().empty()) {
                    res.status = 400;
                    res.set_content(R"({"error": "Title is required"})", JSON_CONTENT_TYPE);
                    return;
                }

                Task new_task = repo_->create_task(body["title"]);
                json response = {
                    {"message", "Task created"},
                    {"task", {{"id", new_task.id}, {"title", new_task.title}, {"completed", new_task.completed}}}
                };

                res.status = 201; // Created
                res.set_content(response.dump(), JSON_CONTENT_TYPE);
            } catch (const json::exception&) {
                res.status = 400; // Bad Request
                res.set_content(R"({"error": "Invalid JSON format"})", JSON_CONTENT_TYPE);
            }
        });

        // PUT /tasks/{id} -> Update task
        svr.Put(R"(/tasks/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
            int id = std::stoi(req.matches[1]);
            try {
                auto body = json::parse(req.body);
                if (repo_->update_task(id, body)) {
                    res.set_content(R"({"message": "Task updated"})", JSON_CONTENT_TYPE);
                } else {
                    res.status = 404; // Not Found
                    res.set_content(R"({"error": "Task not found"})", JSON_CONTENT_TYPE);
                }
            } catch (const json::exception&) {
                res.status = 400;
                res.set_content(R"({"error": "Invalid JSON format"})", JSON_CONTENT_TYPE);
            }
        });

        // DELETE /tasks/{id} -> Delete task
        svr.Delete(R"(/tasks/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
            int id = std::stoi(req.matches[1]);
            if (repo_->delete_task(id)) {
                res.set_content(R"({"message": "Task deleted"})", JSON_CONTENT_TYPE);
            } else {
                res.status = 404;
                res.set_content(R"({"error": "Task not found"})", JSON_CONTENT_TYPE);
            }
        });
    }
};

// 4. MAIN (App Entry Point)

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    // Initialize Server, Repository, and Controller
    httplib::Server svr;
    auto repo = std::make_shared<TaskRepository>();
    TaskController controller(repo);

    // Bind routes to the server
    controller.register_routes(svr);

    std::cout << "[INFO] Starting REST API Server on port 8080..." << std::endl;
    std::cout << "[INFO] Press Ctrl+C to stop." << std::endl;

    // Start listening
    svr.listen("localhost", 8080);

    return 0;
}