#include "worker.h"
#include "job_manager.h"
#include "plugin_manager.h"
#include "config.h"
#include "logger.h"

#include <iostream>
#include <thread>
#include <chrono>
#include <random>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace Worker {

    static std::pair<int, std::pair<std::string, std::string>> runCommand(const std::string& command, int timeout_seconds) {
        std::string stdout_str = "";
        std::string stderr_str = "";
        int exit_code = -1;

#if defined(_WIN32) || defined(_WIN64)
        SECURITY_ATTRIBUTES sa;
        sa.nLength = sizeof(SECURITY_ATTRIBUTES);
        sa.bInheritHandle = TRUE;
        sa.lpSecurityDescriptor = NULL;

        HANDLE hChildStdOutRead, hChildStdOutWrite;
        HANDLE hChildStdErrRead, hChildStdErrWrite;

        CreatePipe(&hChildStdOutRead, &hChildStdOutWrite, &sa, 0);
        SetHandleInformation(hChildStdOutRead, HANDLE_FLAG_INHERIT, 0);

        CreatePipe(&hChildStdErrRead, &hChildStdErrWrite, &sa, 0);
        SetHandleInformation(hChildStdErrRead, HANDLE_FLAG_INHERIT, 0);

        PROCESS_INFORMATION pi;
        std::memset(&pi, 0, sizeof(PROCESS_INFORMATION));

        STARTUPINFOA si;
        std::memset(&si, 0, sizeof(STARTUPINFOA));
        si.cb = sizeof(STARTUPINFOA);
        si.hStdError = hChildStdErrWrite;
        si.hStdOutput = hChildStdOutWrite;
        si.dwFlags |= STARTF_USESTDHANDLES;

        std::string cmd_line = "cmd.exe /c " + command;
        std::vector<char> cmd_buf(cmd_line.begin(), cmd_line.end());
        cmd_buf.push_back('\0');

        BOOL success = CreateProcessA(
            NULL,
            cmd_buf.data(),
            NULL,
            NULL,
            TRUE,
            0,
            NULL,
            NULL,
            &si,
            &pi
        );

        CloseHandle(hChildStdOutWrite);
        CloseHandle(hChildStdErrWrite);

        if (!success) {
            CloseHandle(hChildStdOutRead);
            CloseHandle(hChildStdErrRead);
            return {-1, {"", "Failed to create process"}};
        }

        DWORD waitResult = WaitForSingleObject(pi.hProcess, timeout_seconds * 1000);
        if (waitResult == WAIT_TIMEOUT) {
            TerminateProcess(pi.hProcess, 1);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
            CloseHandle(hChildStdOutRead);
            CloseHandle(hChildStdErrRead);
            return {-1, {"", "Job execution timed out after " + std::to_string(timeout_seconds) + " seconds"}};
        }

        DWORD dwExitCode = 0;
        GetExitCodeProcess(pi.hProcess, &dwExitCode);
        exit_code = (int)dwExitCode;

        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        char buffer[1024];
        DWORD bytesRead;
        while (ReadFile(hChildStdOutRead, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
            buffer[bytesRead] = '\0';
            stdout_str += buffer;
        }
        while (ReadFile(hChildStdErrRead, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
            buffer[bytesRead] = '\0';
            stderr_str += buffer;
        }

        CloseHandle(hChildStdOutRead);
        CloseHandle(hChildStdErrRead);
#else
        std::string full_cmd = command + " 2>&1";
        FILE* pipe = popen(full_cmd.c_str(), "r");
        if (!pipe) {
            return {-1, {"", "popen failed"}};
        }
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            stdout_str += buffer;
        }
        int status = pclose(pipe);
        exit_code = WEXITSTATUS(status);
#endif

        return {exit_code, {stdout_str, stderr_str}};
    }

    void executeJob(Job job) {
        Logger::info("Starting job " + std::to_string(job.id) + ": " + job.command);

        try {
            if (job.job_type == JobType::PLUGIN) {
                std::string target = job.plugin_name.empty() ? job.command : job.plugin_name;
                auto [p_out, p_err] = PluginManager::runPlugin(target);
                JobManager::updateJob(job.id, JobStatus::SUCCESS, job.retries, &p_out, p_err.empty() ? nullptr : &p_err);
                Logger::info("Job " + std::to_string(job.id) + " completed successfully");
            } else {
                auto [exit_code, output] = runCommand(job.command, Config::JOB_TIMEOUT);
                std::string stdout_res = output.first;
                std::string stderr_res = output.second;

                if (exit_code == 0) {
                    JobManager::updateJob(job.id, JobStatus::SUCCESS, job.retries, &stdout_res, nullptr);
                    Logger::info("Job " + std::to_string(job.id) + " completed successfully");
                } else {
                    std::string err_msg = stderr_res.empty() ? (stdout_res.empty() ? "Command exited with status " + std::to_string(exit_code) : stdout_res) : stderr_res;
                    throw std::runtime_error(err_msg);
                }
            }
        } catch (const std::exception& e) {
            job.retries += 1;
            std::string err_msg = e.what();

            Logger::error("Job " + std::to_string(job.id) + " failed (attempt " + std::to_string(job.retries) + "): " + err_msg);

            if (job.retries >= Config::MAX_RETRIES) {
                JobManager::updateJob(job.id, JobStatus::FAILED, job.retries, nullptr, &err_msg);
                JobManager::moveToDlq(job, err_msg);
                Logger::error("Job " + std::to_string(job.id) + " moved to DLQ after " + std::to_string(Config::MAX_RETRIES) + " attempts");
            } else {
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_real_distribution<> dis(0.0, 1.0);
                double delay = std::pow(Config::BACKOFF_BASE, job.retries) + dis(gen);

                JobManager::updateJob(job.id, JobStatus::RETRY, job.retries, nullptr, &err_msg);
                Logger::info("Retrying job " + std::to_string(job.id) + " in " + std::to_string(delay) + " seconds");

                std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(delay * 1000)));

                JobManager::updateJob(job.id, JobStatus::PENDING, job.retries);
            }
        }
    }

    void workerLoop() {
        Logger::info("Worker thread started");
        while (true) {
            Job job;
            if (JobManager::fetchNextJob(job)) {
                executeJob(job);
            } else {
                std::this_thread::sleep_for(std::chrono::seconds(Config::POLL_INTERVAL));
            }
        }
    }

    void startWorkers(int count) {
        Logger::info("Starting " + std::to_string(count) + " worker threads");
        std::vector<std::thread> threads;
        for (int i = 0; i < count; ++i) {
            threads.emplace_back(workerLoop);
        }
        for (auto& t : threads) {
            if (t.joinable()) {
                t.join();
            }
        }
    }
}

