#pragma once
// ab 1.66: Speichern im Hintergrund. Der Spielstand wird im Hauptthread nur zusammengestellt (geänderte Chunks
// neu kodiert, der Rest kommt aus dem Zwischenspeicher der Welt); das Schreiben auf den Speicher (fwrite, fclose,
// umbenennen) erledigt dieser Thread. Kommt ein neuer Stand, während noch geschrieben wird, gewinnt der neueste.
#include <atomic>
#include "FileReplace.h"  // ab 2.17
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class SaveWriter {
public:
    ~SaveWriter() {
        {
            std::lock_guard<std::mutex> l(m_);
            quit_ = true;
        }
        cv_.notify_all();
        if (t_.joinable()) t_.join();
    }
    // Stand übergeben (der Puffer wird übernommen). Rückkehr sofort.
    void submit(const std::string& path, std::vector<uint8_t>&& buf) {
        {
            std::lock_guard<std::mutex> l(m_);
            path_ = path;
            buf_ = std::move(buf);
            pending_ = true;
            if (!t_.joinable()) t_ = std::thread([this] { run(); });
        }
        cv_.notify_all();
    }
    // Warten, bis alles Übergebene auf dem Speicher liegt (vor dem Laden, beim Beenden der App)
    void wait() {
        std::unique_lock<std::mutex> l(m_);
        done_.wait(l, [this] { return !pending_ && !busy_; });
    }
    bool idle() {
        std::lock_guard<std::mutex> l(m_);
        return !pending_ && !busy_;
    }
    // true, wenn ein Schreibvorgang seit der letzten Abfrage fehlgeschlagen ist
    bool takeFailure() { return failed_.exchange(false); }
    int written() const { return written_.load(); }

    static bool writeFile(const std::string& path, const std::vector<uint8_t>& buf) {
        const std::string tmp = path + ".tmp";  // erst temporär, dann umbenennen
        FILE* f = std::fopen(tmp.c_str(), "wb");
        if (!f) return false;
        bool ok = std::fwrite(buf.data(), 1, buf.size(), f) == buf.size();
        ok = (std::fclose(f) == 0) && ok;
        return ok && replaceFile(tmp.c_str(), path.c_str());  // ab 2.17 auch unter Windows
    }

private:
    void run() {
        std::unique_lock<std::mutex> l(m_);
        while (true) {
            cv_.wait(l, [this] { return pending_ || quit_; });
            if (pending_) {
                std::string path = std::move(path_);
                std::vector<uint8_t> buf = std::move(buf_);
                pending_ = false;
                busy_ = true;
                l.unlock();
                const bool ok = writeFile(path, buf);
                if (!ok) failed_ = true; else ++written_;
                l.lock();
                busy_ = false;
                done_.notify_all();
                continue;
            }
            if (quit_) break;
        }
    }
    std::mutex m_;
    std::condition_variable cv_, done_;
    std::thread t_;
    std::string path_;
    std::vector<uint8_t> buf_;
    bool pending_ = false, busy_ = false, quit_ = false;
    std::atomic<bool> failed_{false};
    std::atomic<int> written_{0};
};
